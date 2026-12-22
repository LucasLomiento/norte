#!/usr/bin/env python3
"""Testa a barra em páginas HTTPS e HTTP locais e perfis descartáveis no Xvfb.

Precisa das dependências do testar_movimento.py, OpenSSL, certutil (NSS) e
PyGObject com GTK 3 para ler a área de transferência da sessão de teste.
"""

import argparse
from contextlib import contextmanager, ExitStack
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from io import BytesIO
import json
import os
from pathlib import Path
import ssl
import subprocess
import sys
import tempfile
import threading
import time

from PIL import Image

from testar_movimento import acao, preparar, processo, tela


CAMINHO = "/watch?v=norte"
DOMINIO = "www.example.com"
URL = "https://" + DOMINIO + CAMINHO


def certificado():
    # O certificado e a confiança existem apenas no HOME temporário.
    pasta = Path.home()
    if (not pasta.name.startswith("norte-endereco-")
            or os.environ.get("XDG_CURRENT_DESKTOP") != "Xvfb"
            or os.environ.get("XDG_RUNTIME_DIR") != str(pasta)):
        raise RuntimeError("O teste exige um HOME isolado. Execute pelo main().")
    banco = pasta / ".pki/nssdb"
    banco.mkdir(parents=True)
    (pasta / "extensoes").write_text(
        "basicConstraints=CA:FALSE\nextendedKeyUsage=serverAuth\n"
        "subjectAltName=DNS:*.example.com,DNS:example.com,DNS:localhost\n")

    def executar(*args):
        subprocess.run(args, check=True, cwd=pasta, stderr=subprocess.PIPE)

    executar("openssl", "req", "-x509", "-newkey", "ec",
             "-pkeyopt", "ec_paramgen_curve:P-256", "-nodes", "-days", "1",
             "-subj", "/CN=Norte local", "-addext", "basicConstraints=critical,CA:TRUE",
             "-keyout", "ca.key", "-out", "ca.pem")
    executar("openssl", "req", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:P-256",
             "-nodes", "-subj", "/CN=www.example.com", "-keyout", "site.key",
             "-out", "site.csr")
    executar("openssl", "x509", "-req", "-in", "site.csr", "-CA", "ca.pem",
             "-CAkey", "ca.key", "-days", "1", "-extfile", "extensoes", "-out", "site.pem")
    executar("certutil", "-N", "--empty-password", "-d", f"sql:{banco}")
    executar("certutil", "-A", "-d", f"sql:{banco}", "-n", "Norte local",
             "-t", "C,,", "-i", "ca.pem")
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.load_cert_chain(pasta / "site.pem", pasta / "site.key")
    return ctx


class Site(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        self.server.pedidos.append((self.headers["Host"], self.path))
        if self.path == "/app.webmanifest":
            tipo = "application/manifest+json"
            corpo = json.dumps(dict(
                name="Horizonte", short_name="Horizonte", start_url=CAMINHO,
                display="standalone", scope="/",
                icons=[dict(src="/icone.png", sizes="512x512", type="image/png")]
            )).encode()
        elif self.path in ("/icone.png", "/favicon.ico"):
            tipo = "image/png"
            icone = BytesIO()
            Image.new("RGB", (512, 512), "#25ad93").save(icone, format="PNG")
            corpo = icone.getvalue()
        elif self.path == "/sw.js":
            tipo = "application/javascript"
            corpo = b"self.onfetch = () => {};"
        elif self.path == "/instalavel":
            tipo, corpo = "text/plain", b"ok"
        else:
            tipo = "text/html"
            corpo = b"""<!doctype html><meta charset="utf-8">
                <title>Horizonte</title><link rel="manifest" href="/app.webmanifest">
                <style>body{background:#243141;color:white;font:20px sans-serif;
                             margin:80px}</style><p>Horizonte</p>
                <script>onbeforeinstallprompt = () => fetch('/instalavel');
                navigator.serviceWorker?.register('/sw.js');</script>"""
        self.send_response(200)
        self.send_header("Content-Type", tipo)
        self.send_header("Content-Length", str(len(corpo)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(corpo)


@contextmanager
def servidor(ctx=None):
    with ThreadingHTTPServer(("127.0.0.1", 0), Site) as srv:
        srv.pedidos = []
        if ctx:
            srv.socket = ctx.wrap_socket(srv.socket, server_side=True)
        thread = threading.Thread(target=srv.serve_forever, daemon=True)
        thread.start()
        try:
            yield srv
        finally:
            srv.shutdown()
            thread.join()


def aguardar(predicado, limite=6):
    fim = time.monotonic() + limite
    while time.monotonic() < fim:
        if predicado():
            return True
        time.sleep(.06)
    return False


def tecla(*teclas):
    acao("key-fast", *teclas, espera=.12)


def testar(binario, saida, completo=False):
    import gi
    gi.require_version("Gtk", "3.0")
    gi.require_version("Gdk", "3.0")
    from gi.repository import Gdk, Gtk

    area = Gtk.Clipboard.get(Gdk.SELECTION_CLIPBOARD)

    def copiar():
        tecla("ctrl+c")
        return area.wait_for_text()

    def visivel():
        # A seleção que começa no segundo caractere não recebe o protocolo
        # da cópia enriquecida do Chromium.
        tecla("Home", "Right", "shift+End")
        resto = copiar()
        tecla("Home", "shift+Right")
        return copiar() + resto

    def colar(texto):
        area.set_text(texto, -1)
        tecla("ctrl+l", "ctrl+v")
        fim = time.monotonic() + .55
        while time.monotonic() < fim:
            while Gtk.events_pending():
                Gtk.main_iteration_do(False)
            time.sleep(.01)

    def foto(nome, altura=61):
        imagem = tela(0, 0, 1280, altura)
        if saida:
            imagem.save(saida / (nome + ".png"))
        return imagem

    with ExitStack() as pilha:
        https = pilha.enter_context(servidor(certificado()))
        http = pilha.enter_context(servidor())
        perfil = Path.home() / "perfil"
        preparar(perfil, URL, False)
        if completo:
            pref = perfil / "Default/Preferences"
            dados = json.loads(pref.read_text())
            dados["omnibox"] = dict(prevent_url_elisions=True)
            pref.write_text(json.dumps(dados))
        regras = (f"MAP *.example.com:443 127.0.0.1:{https.server_port}, "
                  f"MAP *.example.com:8443 127.0.0.1:{https.server_port}, "
                  f"MAP example.com:443 127.0.0.1:{https.server_port}, "
                  f"MAP nome-invalido.example.org:443 127.0.0.1:{https.server_port}, "
                  f"MAP *.example.com:80 127.0.0.1:{http.server_port}, "
                  f"MAP example.com:80 127.0.0.1:{http.server_port}, "
                  "MAP * ~NOTFOUND, EXCLUDE 127.0.0.1")
        comando = [binario, f"--user-data-dir={perfil}", "--ozone-platform=x11",
                   "--window-size=1280,820", "--window-position=0,0",
                   "--force-device-scale-factor=1", "--lang=pt-BR", "--test-type",
                   "--force-dark-mode", "--disable-gpu", "--no-first-run", "--disable-sync",
                   "--no-default-browser-check", "--disable-background-networking",
                   "--disable-component-update", "--no-proxy-server", "--password-store=basic",
                   f"--host-resolver-rules={regras}", URL]
        norte = pilha.enter_context(processo(comando))
        if not aguardar(lambda: (DOMINIO, CAMINHO) in https.pedidos, 12):
            foto("erro-inicio", 820)
            raise RuntimeError("A página HTTPS não abriu")
        instalavel = aguardar(lambda: (DOMINIO, "/instalavel") in https.pedidos)
        assert instalavel, https.pedidos
        print("OK página instalável", flush=True)
        time.sleep(1)
        foto("inicial", 820)
        acao("move", 640, 260)
        repouso = foto("1-repouso")
        acao("move", 510, 25)
        ponteiro = foto("2-ponteiro")
        acao("click", 510, 25)
        clique = foto("3-clique")
        copia = copiar()
        acao("click", 510, 25)
        cursor = foto("4-cursor")
        tecla("ctrl+l")
        atalho = foto("5-atalho")
        leitura = visivel()
        print("Visível", leitura, "Cópia", copia, flush=True)
        assert leitura == (URL if completo else "example.com" + CAMINHO), leitura
        assert copia == URL, copia
        acao("click", 520, 260)
        acao("click", 512, 25, 3)
        foto("menu", 540)
        tecla("Escape")
        acao("click", 520, 260)

        def posicao(im, inicio, fim):
            # A janela tem largura e escala fixas. Conte apenas o miolo
            # do campo para excluir o contorno e os cantos.
            return [x for x in range(inicio, fim)
                    if any(max(im.getpixel((x, y))) >= 145 for y in range(12, 36))]

        for nome, im in [("repouso", repouso), ("ponteiro", ponteiro),
                         ("seleção", clique), ("cursor", cursor), ("atalho", atalho)]:
            x = posicao(im, 315, 750)
            controles = posicao(im, 1226, 1251)
            assert x, f"Endereço invisível em {nome}"
            print(nome, x[0], x[-1], "controles", controles[0:1], flush=True)
            assert abs(x[0] - 319) <= 1 and abs(x[-1] - posicao(repouso, 315, 750)[-1]) <= 3
            if nome != "repouso":
                assert controles and abs((controles[0] + controles[-1]) / 2 - 1238) < 2
                assert posicao(im, 1200, 1226), "A estrela sumiu"
                assert not posicao(im, 1040, 1200), "Ação extra na barra"

        acao("move", 1238, 24)
        antes = foto("6-ponteiro-icone", 500)
        acao("click", 1238, 24)
        painel = foto("6-painel", 500)
        # O painel parte do ícone, na ponta direita da barra.
        assert painel.getpixel((1180, 94)) != antes.getpixel((1180, 94))
        assert painel.getpixel((340, 94)) == antes.getpixel((340, 94))
        assert posicao(painel, 1226, 1251)
        tecla("Escape")
        acao("click", 520, 260)
        area.clear()
        tecla("ctrl+shift+c")
        assert aguardar(lambda: area.wait_for_text() == URL), "Falha ao copiar o link da página"
        print("OK Ctrl+Shift+C com o endereço completo", flush=True)
        # Clique duplo seleciona a palavra que de fato está sob o ponteiro.
        if not completo:
            acao("click", 425, 25, espera=0)
            acao("click", 425, 25, espera=.1)
            foto("selecao-dupla")
            palavra = copiar()
            assert palavra == "watch", palavra
            print("OK seleção com clique duplo", flush=True)
        tecla("ctrl+l", "Return")
        assert aguardar(lambda: https.pedidos.count((DOMINIO, CAMINHO)) >= 2), https.pedidos
        time.sleep(.4)
        tecla("ctrl+l", "End", "x")
        foto("7-editado", 250)
        tecla("ctrl+a")
        editado = copiar()
        print("Cópia editada", editado, flush=True)
        assert editado == URL + "x", editado
        tecla("End", "Return")
        assert aguardar(lambda: (DOMINIO, CAMINHO + "x") in https.pedidos), https.pedidos
        print("OK destino após editar o parâmetro", flush=True)
        time.sleep(.4)
        tecla("ctrl+l", "End", "y")
        tecla("ctrl+t")
        time.sleep(.4)
        # O exemplo de busca é cinza e mais fraco que o texto do endereço.
        # Pule a lupa e a primeira letra, onde o cursor pisca.
        def exemplo(im):
            return [x for x in range(400, 735)
                    if any(min(im.getpixel((x, y))) >= 74 for y in range(14, 35))]

        nova = exemplo(foto("8-nova-aba", 240))
        assert len(nova) > 50, "Faltou o exemplo de busca com foco na nova aba"
        acao("click", 1104, 717)
        fora = exemplo(foto("8-sem-foco"))
        acao("click", 624, 24)
        dentro = exemplo(foto("8-com-foco"))
        tecla("x")
        assert not exemplo(foto("8-digitando")), "Exemplo visível durante a edição"
        tecla("ctrl+a", "BackSpace")
        vazio = exemplo(foto("8-vazia"))
        for pontos in (fora, dentro, vazio):
            assert len(pontos) > 50 and abs(pontos[-1] - nova[-1]) <= 1, pontos
        print("OK exemplo de busca estável na nova aba", flush=True)
        tecla("ctrl+w")
        time.sleep(.5)
        foto("9-volta")
        tecla("Return")
        assert aguardar(lambda: (DOMINIO, CAMINHO + "xy") in https.pedidos), https.pedidos
        print("OK edição preservada ao trocar de aba", flush=True)
        time.sleep(.4)
        # O texto colado começa com o mesmo domínio visível, mas o novo
        # endereço não deve herdar o www oculto da página anterior.
        colar("example.com/substituido")
        tecla("Return")
        assert aguardar(lambda: ("example.com", "/substituido") in https.pedidos), https.pedidos
        print("OK colagem por cima do endereço todo", flush=True)
        time.sleep(.4)
        for url, esperado in [
            ("https://example.com/sem-www", "example.com/sem-www"),
            ("https://www.example.com:8443/porta", "example.com:8443/porta"),
            ("https://blog.example.com/notas?q=42#teste", "blog.example.com/notas?q=42#teste"),
            ("http://www.example.com/aberto", "http://example.com/aberto")
        ]:
            colar(url)
            foto("colado-" + url.split("/")[2])
            tecla("Return")
            time.sleep(1)
            acao("move", 550, 26)
            foto("site-" + url.split("/")[2])
            tecla("ctrl+l")
            inteiro = copiar()
            campo = visivel()
            print("Campo", campo, "Cópia", inteiro, flush=True)
            assert inteiro == url and campo == (url if completo else esperado), (inteiro, campo)
            if ":8443" in url:
                tecla("ctrl+l", "End", "x", "Return")
                assert aguardar(lambda: (DOMINIO + ":8443", "/portax") in https.pedidos)
                time.sleep(.4)
        tecla("ctrl+l", "End", "z", "Return")
        assert aguardar(lambda: (DOMINIO, "/abertoz") in http.pedidos), http.pedidos
        print("OK destino de HTTP editado", flush=True)
        # O certificado local não cobre este domínio. O aviso em vermelho
        # e o protocolo devem ficar visíveis sem passar pela página de erro.
        url_erro = "https://nome-invalido.example.org/erro"
        colar(url_erro)
        tecla("Return")

        def aviso_vermelho():
            aviso = tela(310, 12, 104, 24).convert("RGB")
            cores = aviso.getcolors(maxcolors=aviso.width * aviso.height)
            return sum(n for n, (r, g, b) in cores
                       if r > 180 and r > g + 60 and r > b + 60) > 40

        assert aguardar(aviso_vermelho), "Faltou o aviso de certificado inválido"
        foto("certificado-invalido", 820)
        tecla("ctrl+l")
        campo = visivel()
        assert campo == url_erro, campo
        print("OK alerta e endereço completo com certificado inválido", flush=True)
        tecla("ctrl+shift+w")
        if norte.wait(timeout=6):
            raise RuntimeError("O Norte não encerrou normalmente")


def main():
    src = Path(os.getenv("NAVEGADOR_SRC", "~/Work/navegador-chromium/src"))
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binario", type=Path, nargs="?", default=src / "out/release/chrome")
    parser.add_argument("--saida", type=Path)
    parser.add_argument("--completo", action="store_true")
    args = parser.parse_args()
    binario = args.binario.expanduser().resolve(strict=True)
    if args.saida:
        args.saida = args.saida.resolve()
        args.saida.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="norte-endereco-") as pasta:
        ambiente = dict(PATH=os.environ["PATH"], LANG="C.UTF-8", LANGUAGE="pt_BR", HOME=pasta,
                        XDG_RUNTIME_DIR=pasta, XDG_CURRENT_DESKTOP="Xvfb",
                        XDG_SESSION_TYPE="x11", NAVEGADOR_VIDRO="1", GIO_USE_VFS="local")
        subprocess.run([
            "xvfb-run", "-a", "-s", "-screen 0 1360x900x24 -nolisten tcp -noreset",
            "dbus-run-session", "--", sys.executable, "-c",
            "from testar_endereco import *; testar(sys.argv[1], "
            "Path(sys.argv[2]) if sys.argv[2] else None, sys.argv[3]=='1')",
            binario, args.saida or "", str(int(args.completo))],
            cwd=Path(__file__).resolve().parent, env=ambiente, check=True)


if __name__ == "__main__":
    main()
