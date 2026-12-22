#!/usr/bin/env python3
"""Confere uma troca de Chromium num perfil criado no Xvfb.

Uso: python3 tools/testar_migracao.py /caminho/antigo /caminho/novo
"""

import argparse
from contextlib import closing
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
from queue import Queue
import sqlite3
import subprocess
import sys
import tempfile
import threading
import time

import testar_movimento as t


# A página informa ao servidor local o que leu antes de escrever. A cada
# abertura, os quatro valores devem indicar o mesmo número de visitas.
PAGINA = b"""<!doctype html><title>Diario</title>
<body style="background:#243141">
<a download="roteiro.txt" href="/baixar">Roteiro</a>
<script>
const enviar = dados => fetch("/resultado", {method:"POST",body:JSON.stringify(dados)});
window.addEventListener("keydown", evento => {
  if (evento.key === "k") enviar({tecla:evento.key, foco:document.hasFocus()});
}, {once:true});
const ler = req => new Promise((resolve, reject) => {
  req.onsuccess = () => resolve(req.result);
  req.onerror = () => reject(req.error);
});
(async () => {
  const abrir = indexedDB.open("diario",1);
  abrir.onupgradeneeded = () => abrir.result.createObjectStore("notas");
  const db = await ler(abrir);
  const gravado = await ler(db.transaction("notas").objectStore("notas").get(1));
  const anterior = [localStorage.getItem("etapa"), sessionStorage.getItem("etapa"),
                    gravado, document.cookie];
  const proxima = String(Number(gravado || 0) + 1);
  const transacao = db.transaction("notas","readwrite");
  await ler(transacao.objectStore("notas").put(proxima,1));
  await new Promise((resolve, reject) => {
    transacao.oncomplete = resolve;
    transacao.onabort = () => reject(transacao.error);
  });
  db.close();
  localStorage.setItem("etapa",proxima);
  sessionStorage.setItem("etapa",proxima);
  document.cookie = "etapa=" + proxima + "; Max-Age=3600; SameSite=Strict; Path=/";
  if (!gravado) document.querySelector("a").click();
  await enviar(anterior);
})().catch(erro => enviar({erro:String(erro)}));
</script>"""


class Servidor(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def do_GET(self):
        if self.path == "/":
            dados = PAGINA
            tipo = "text/html"
        elif self.path == "/baixar":
            dados = b"Roteiro de viagem"
            tipo = "text/plain"
        else:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Type", tipo)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(dados)))
        self.end_headers()
        self.wfile.write(dados)

    def do_POST(self):
        if self.path != "/resultado":
            self.send_error(404)
            return
        dados = self.rfile.read(int(self.headers["Content-Length"]))
        self.server.fila.put(json.loads(dados))
        self.send_response(204)
        self.end_headers()


IDADE = 120 * 86400 * 1_000_000  # microssegundos


def verificar_download(perfil, envelhecer):
    # O navegador está fechado. Mexer na data só no histórico de teste.
    with closing(sqlite3.connect(perfil / "Default/History")) as db:
        linhas = db.execute(
            "SELECT id, state, start_time FROM downloads "
            "WHERE target_path LIKE '%/roteiro.txt'").fetchall()
        assert len(linhas) == 1 and linhas[0][1] == 1, linhas
        if envelhecer:
            db.execute("UPDATE downloads SET start_time=start_time-?, "
                       "end_time=end_time-? WHERE id=?", (IDADE, IDADE, linhas[0][0]))
            db.commit()
        return linhas[0][2] - (IDADE if envelhecer else 0)


def favorito(perfil, url):
    raizes = json.loads((perfil / "Default/Bookmarks").read_text())["roots"]
    ids = [item["guid"] for raiz in raizes.values() for item in raiz["children"]
           if item.get("url") == url]
    assert len(ids) == 1, ids
    return ids[0]


def conferir_nome_da_aba(etapa):
    import gi
    gi.require_version("Gtk", "3.0")
    gi.require_version("Gdk", "3.0")
    from gi.repository import Gdk, Gtk

    # Duplo clique seleciona o nome no editor da lateral. Ler o texto evita
    # depender do desenho das letras ou de um arquivo de sessão específico.
    area = Gtk.Clipboard.get(Gdk.SELECTION_CLIPBOARD)
    area.set_text("", -1)
    y = 130 + t.divisor() + 23
    t.acao("click", 75, y, espera=0)
    t.acao("click", 75, y, espera=.2)
    t.acao("key-fast", "ctrl+c", espera=.18)
    nome = area.wait_for_text()
    esperado = ("Diario", "Caderno", "Caderno", "Viagem")[etapa]
    assert nome == esperado, (etapa, nome, esperado)
    if etapa == 0 or etapa == 2:
        t.acao("type", "Caderno" if etapa == 0 else "Viagem")
        t.acao("key", "Return")
    else:
        t.acao("type", "Cancelar")
        t.acao("key", "Escape")
    print("OK nome da aba", nome, flush=True)


def testar(antigo, novo):
    pasta = Path.home()
    assert pasta.name.startswith("norte-migracao-") and os.getenv("XDG_RUNTIME_DIR") == str(pasta)
    perfil = pasta / "perfil"
    downloads = pasta / "downloads"
    downloads.mkdir()
    with ThreadingHTTPServer(("127.0.0.1", 0), Servidor) as servidor:
        servidor.fila = Queue()
        thread = threading.Thread(target=servidor.serve_forever, daemon=True)
        thread.start()
        try:
            url = f"http://127.0.0.1:{servidor.server_port}/"
            t.preparar(perfil, url, True)
            pref = perfil / "Default/Preferences"
            dados = json.loads(pref.read_text())
            dados["session"] = dict(restore_on_startup=1)
            dados["download"] = dict(default_directory=str(downloads), prompt_for_download=False)
            pref.write_text(json.dumps(dados))
            for i, executavel in enumerate((antigo, antigo, novo, novo)):
                comando = [
                    executavel, f"--user-data-dir={perfil}", "--ozone-platform=x11",
                    "--window-position=0,0", "--window-size=1280,820", "--test-type",
                    "--force-device-scale-factor=1", "--force-dark-mode",
                    "--no-first-run", "--no-default-browser-check", "--disable-gpu",
                    "--disable-background-networking", "--no-proxy-server", "--disable-sync",
                    "--password-store=basic", "--disable-component-update",
                    "--host-resolver-rules=MAP * ~NOTFOUND, EXCLUDE 127.0.0.1",
                    url if not i else "--restore-last-session"]
                with t.processo(comando) as norte:
                    lido = servidor.fila.get(timeout=20)
                    print("Abertura", i+1, lido, flush=True)
                    esperado = [str(i)] * 3 + [f"etapa={i}"] if i else [None, None, None, ""]
                    assert lido == esperado, (lido, esperado)
                    time.sleep(1.2)
                    assert (downloads / "roteiro.txt").read_bytes() == b"Roteiro de viagem"
                    # Uma aba pode estar visível sem receber o teclado. Não
                    # clique nem use um atalho do navegador antes desta tecla.
                    t.acao("key", "k")
                    recebido = servidor.fila.get(timeout=4)
                    assert recebido == {"tecla": "k", "foco": True}, (i, recebido)
                    print("OK a primeira tecla chegou à página", flush=True)
                    # Ao reabrir, Ctrl+D deve editar o mesmo favorito.
                    t.acao("key", "ctrl+d")
                    t.acao("key", "Return")
                    conferir_nome_da_aba(i)
                    t.acao("key", "ctrl+shift+w")
                    if norte.wait(timeout=8):
                        raise RuntimeError("O navegador não encerrou normalmente")
                if i == 0:
                    id_inicial = favorito(perfil, url)
                else:
                    assert favorito(perfil, url) == id_inicial
                espacos = json.loads(pref.read_text())["navegador"]["espacos"]
                assert espacos["ativo"] == "Casa", espacos["ativo"]
                assert [x["id"] for x in espacos["lista"]] == ["Casa", "Rua", "Parque"]
                for nome in ("Casa", "Rua", "Parque"):
                    pasta_fixa, site = espacos["fixos"][nome]
                    assert site["id"] == "Viagem" + nome
                    assert [x["id"] for x in pasta_fixa["itens"]] == [nome + str(j) for j in range(3)]
                data = verificar_download(perfil, i == 1)
                if i == 1:
                    data_antiga = data
                elif i >= 2:
                    assert data == data_antiga
        finally:
            servidor.shutdown()
            thread.join()
    print("OK sessão, foco, cookies, IndexedDB, localStorage, espaços, fixados, favorito e download antigo")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("antigo", type=Path)
    parser.add_argument("novo", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="norte-migracao-") as pasta:
        env = dict(PATH=os.environ["PATH"], HOME=pasta, XDG_RUNTIME_DIR=pasta,
                   LANG="C.UTF-8", XDG_SESSION_TYPE="x11", XDG_CURRENT_DESKTOP="Xvfb")
        subprocess.run([
            "xvfb-run", "-a", "-s", "-screen 0 1360x900x24 -nolisten tcp -noreset",
            "dbus-run-session", "--", sys.executable, "-c",
            "import sys, testar_migracao as m; m.testar(*sys.argv[1:])",
            args.antigo.expanduser().resolve(strict=True),
            args.novo.expanduser().resolve(strict=True)], env=env, cwd=t.FERRAMENTAS, check=True)


if __name__ == "__main__":
    main()
