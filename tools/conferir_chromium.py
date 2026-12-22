#!/usr/bin/env python3
"""Mostra o que precisa de revisão antes de atualizar o Chromium do Norte.

    python3 -I tools/conferir_chromium.py 159.0.8154.112 [--diff]

As duas tags devem estar disponíveis no Git do Chromium. A árvore de trabalho
e o índice ficam intocados. Use --diff para ler as mudanças próximas às nossas.
"""

import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile


RAIZ = Path(__file__).resolve().parents[1]
SRC = Path(os.getenv("NAVEGADOR_SRC", "~/Work/navegador-chromium/src")).expanduser()
CONFIG = "testing/variations/fieldtrial_testing_config.json"


def git(*args, pasta=SRC, dados=None):
    return subprocess.check_output(["git", *args], cwd=pasta, input=dados)


def arquivos(diff):
    for parte in re.split(rb"(?m)^diff --git ", diff)[1:]:
        nome = parte.split(b"\n", 1)[0].split()[-1].split(b"/", 1)[1]
        yield nome.decode(), parte


def trechos(diff):
    for parte in re.split(rb"(?m)^(?=@@ -)", diff)[1:]:
        linha = int(re.match(rb"@@ -(\d+)", parte)[1])
        alteradas = []
        # Coordenadas da base original. O contexto não é alteração e
        # linhas acrescentadas não avançam o contador da versão antiga.
        for texto in parte.splitlines()[1:]:
            if texto.startswith((b"-", b"+")):
                alteradas.append(linha)
            if texto.startswith((b" ", b"-")):
                linha += 1
        if alteradas:
            yield min(alteradas), max(alteradas), parte


def conferir(antiga, nova, patches, detalhes):
    diff = git("diff", "--no-renames", "-U0", antiga, nova, "--", *patches)
    mudancas = dict(arquivos(diff))
    perto = 0
    for nome, parte in sorted(mudancas.items()):
        norte = list(trechos(patches[nome]))
        vizinhos = [(i, bloco) for i, j, bloco in trechos(parte)
                    if any(i <= fim + 15 and j >= inicio - 15 for inicio, fim, _ in norte)]
        if vizinhos:
            perto += 1
            print(nome, "linhas", ", ".join(str(i) for i, _ in vizinhos))
            if detalhes:
                for _, bloco in vizinhos:
                    print(bloco.decode(errors="replace").rstrip())
    print(f"Dos {len(patches)} arquivos, {len(mudancas)} mudaram no Chromium "
          f"e {perto} têm alterações a até 15 linhas das do Norte.")


def ensaiar(nova, patches, pasta):
    # Compartilhar os objetos para o merge de três vias, mas usar um índice
    # próprio e materializar somente os arquivos que o Norte modifica.
    pasta.mkdir()
    git("init", "-q", pasta=pasta)
    objetos = git("rev-parse", "--path-format=absolute", "--git-path", "objects")
    (pasta / ".git/objects/info/alternates").write_bytes(objetos)
    indice = git("ls-tree", "-rz", nova, "--", *patches)
    git("update-index", "-z", "--index-info", pasta=pasta, dados=indice)
    git("checkout-index", "-au", pasta=pasta)
    subprocess.run([sys.executable, "-I", RAIZ / "tools/reaplicar.py", RAIZ, pasta],
                   check=True)
    aplicados = git("diff-index", "--cached", "--name-only", "--diff-filter=AMD",
                    nova, "--", *patches, pasta=pasta)
    return set(aplicados.decode().splitlines()) == patches.keys() and not git(
        "ls-files", "-u", pasta=pasta)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("versao")
    parser.add_argument("--diff", action="store_true")
    args = parser.parse_args()
    if not re.fullmatch(r"\d+\.\d+\.\d+\.\d+", args.versao):
        parser.error("Indique a versão com quatro números")
    antiga = "refs/tags/" + (RAIZ / "CHROMIUM_VERSION").read_text().strip()
    nova = "refs/tags/" + args.versao
    # A cópia do ensaio tem acesso aos objetos, mas não às referências.
    try:
        antiga, nova = (git("rev-parse", "--verify", tag + "^{commit}").decode().strip()
                        for tag in (antiga, nova))
    except subprocess.CalledProcessError:
        parser.error("Baixe as duas tags na árvore do Chromium antes da comparação")
    patches = {nome: parte for p in sorted((RAIZ / "patches").glob("*.patch"))
               for nome, parte in arquivos(p.read_bytes())}
    conferir(antiga, nova, patches, args.diff)
    with tempfile.TemporaryDirectory(prefix="norte-ensaio-") as tmp:
        pasta = Path(tmp)
        for nome, tag in (("antes", antiga), ("depois", nova)):
            (pasta / nome).write_bytes(git("show", f"{tag}:{CONFIG}"))
        sys.stdout.flush()
        subprocess.run([sys.executable, "-I", RAIZ / "tools/lista_de_teste.py",
                        "comparar", pasta / "antes", pasta / "depois"], check=True)
        if not ensaiar(nova, patches, pasta / "src"):
            sys.exit("Há arquivos que precisam de resolução manual.")


if __name__ == "__main__":
    main()
