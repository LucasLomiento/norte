#!/usr/bin/env python3
"""Testa o bloqueador do Norte na primeira página, sem sair da máquina.

    python3 tools/testar_bloqueador.py [caminho/do/chrome]

Usa a lista de rede do pacote ao lado do binário e o modo headless do Norte.
"""

import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import subprocess
import tempfile
import threading


class Pagina(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        self.server.pedidos.append(self.path)
        if self.path == "/":
            host = f"http://anuncios.test:{self.server.server_port}"
            resposta = f"""<!doctype html><body>
                <script src="{host}/ads/cbr.js"></script>
                <script src="{host}/notas.js"></script>"""
            tipo = "text/html"
        elif self.path in ("/ads/cbr.js", "/notas.js"):
            nome = "anuncio" if self.path.startswith("/ads/") else "controle"
            resposta = f'document.body.dataset.{nome} = "sim"'
            tipo = "application/javascript"
        else:
            self.send_error(404)
            return
        corpo = resposta.encode()
        self.send_response(200)
        self.send_header("Content-Type", tipo)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(corpo)))
        self.end_headers()
        self.wfile.write(corpo)


def testar(binario, servidor, pasta):
    permitido = pasta / "permitido/Default"
    permitido.mkdir(parents=True)
    prefs = dict(profile=dict(default_content_setting_values=dict(subresource_filter=1)))
    (permitido / "Preferences").write_text(json.dumps(prefs))
    for nome, perfil, permitir in [("primeira página", "novo", False),
                                   ("perfil reaberto", "novo", False),
                                   ("filtro desligado", "permitido", True)]:
        servidor.pedidos.clear()
        teste = subprocess.run([
            "dbus-run-session", "--", binario, "--headless", "--dump-dom",
            f"--user-data-dir={pasta / perfil}", "--no-first-run", "--disable-gpu",
            "--no-default-browser-check", "--disable-sync", "--no-proxy-server",
            "--disable-background-networking", "--disable-component-update",
            "--password-store=basic", "--host-resolver-rules=MAP *.test 127.0.0.1, "
            "MAP * ~NOTFOUND, EXCLUDE 127.0.0.1",
            f"http://leitura.test:{servidor.server_port}/"],
            env=dict(HOME=pasta, PATH=os.environ["PATH"], XDG_RUNTIME_DIR=pasta,
                     LANG="C.UTF-8", GIO_USE_VFS="local", TMPDIR=pasta),
            capture_output=True, text=True, timeout=20)
        if teste.returncode:
            raise RuntimeError(teste.stderr[-2000:])
        # Conferir tanto o pedido recebido pelo servidor quanto a execução.
        for pedido, campo, esperado in [("/notas.js", "controle", True),
                                         ("/ads/cbr.js", "anuncio", permitir)]:
            chegou = pedido in servidor.pedidos
            executou = f'data-{campo}="sim"' in teste.stdout
            if chegou != esperado or executou != esperado:
                raise AssertionError(f"{nome}, {pedido}, {chegou=}, {executou=}")
        print("OK", nome)


def main():
    src = Path(os.getenv("NAVEGADOR_SRC", "~/Work/navegador-chromium/src"))
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binario", type=Path, nargs="?", default=src / "out/release/chrome")
    binario = parser.parse_args().binario.expanduser().resolve(strict=True)
    listas = binario.parent / "bloqueador"
    if not all((listas / nome).is_file() for nome in ("VERSAO", "Filtering Rules")):
        parser.error(f"Faltam as listas do pacote em {listas}")
    with ThreadingHTTPServer(("127.0.0.1", 0), Pagina) as servidor:
        servidor.pedidos = []
        thread = threading.Thread(target=servidor.serve_forever, daemon=True)
        thread.start()
        try:
            with tempfile.TemporaryDirectory(prefix="norte-bloqueador-") as pasta:
                testar(binario, servidor, Path(pasta))
        finally:
            servidor.shutdown()
            thread.join()


if __name__ == "__main__":
    main()
