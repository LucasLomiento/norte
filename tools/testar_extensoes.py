#!/usr/bin/env python3
"""Mede o ícone e testa o botão de extensões no Xvfb com uma extensão local."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import testar_movimento as t


def testar(binario, saida):
    def foto(nome, altura=56):
        im = t.tela(1024, 0, 256, altura)
        if saida:
            im.save(Path(saida) / (nome + ".png"))
        return im

    extensao = Path.home() / "extensao"
    extensao.mkdir()
    (extensao / "manifest.json").write_text(json.dumps(dict(
        name="Notas", version="1", manifest_version=3,
        action=dict(default_title="Notas"))))
    with t.paginas() as inicio, t.navegador(
            binario, "extensoes", "x11", inicio,
            opcoes=[f"--load-extension={extensao}"]):
        t.acao("move", 680, 345)
        antes = foto("repouso", 340)
        t.acao("key", "ctrl+l")
        foco = foto("foco")
        t.acao("key", "Escape")
        t.acao("click", 680, 345)
        # O desenho tem 16 px e o alvo de clique tem 32. Clique a 13 px
        # do centro para testar também a área livre em volta do desenho.
        t.acao("click", 1240, 24)
        t.acao("move", 680, 345)
        menu = foto("menu", 340)
        t.acao("key", "Escape")
        depois = foto("depois", 340)
        assert antes.getpixel((90, 130)) == t.FUNDO
        assert menu.getpixel((90, 130)) != t.FUNDO, "O menu não abriu"
        assert depois.getpixel((90, 130)) == t.FUNDO, "O menu não fechou"

        # Escala 1, janela de 1280 px, tema escuro e botões de janela ocultos.
        # Contar também os pixels das bordas suavizadas do ícone branco.
        for estado, im in [("repouso", antes), ("foco", foco),
                           ("menu", menu), ("depois", depois)]:
            fundo = min(im.getpixel((218, 24)))
            pixels = [(x, y) for x in range(213, 245) for y in range(8, 40)
                      if min(im.getpixel((x, y))) > fundo + 22]
            assert pixels, f"Sem ícone em {estado}"
            xs, ys = zip(*pixels)
            tamanho = (max(xs) - min(xs) + 1, max(ys) - min(ys) + 1)
            centro = ((min(xs) + max(xs) + 1) / 2, (min(ys) + max(ys) + 1) / 2)
            print(estado, tamanho, centro, flush=True)
            assert tamanho == (16, 16), (estado, tamanho)
            assert centro == (229, 24), (estado, centro)
    print("OK ícone, foco e área de clique das extensões")


def main():
    src = Path(os.getenv("NAVEGADOR_SRC", "~/Work/navegador-chromium/src"))
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binario", type=Path, nargs="?", default=src / "out/release/chrome")
    parser.add_argument("--saida", type=Path)
    args = parser.parse_args()
    if args.saida:
        args.saida.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="norte-extensoes-") as pasta:
        env = dict(PATH=os.environ["PATH"], HOME=pasta, XDG_RUNTIME_DIR=pasta,
                   LANG="C.UTF-8", XDG_SESSION_TYPE="x11", XDG_CURRENT_DESKTOP="Xvfb")
        subprocess.run([
            "xvfb-run", "-a", "-s", "-screen 0 1360x900x24 -nolisten tcp -noreset",
            "dbus-run-session", "--", sys.executable, "-c",
            "import sys, testar_extensoes as e; e.testar(*sys.argv[1:])",
            args.binario.expanduser().resolve(strict=True),
            args.saida.resolve() if args.saida else ""], env=env, cwd=t.FERRAMENTAS, check=True)


if __name__ == "__main__":
    main()
