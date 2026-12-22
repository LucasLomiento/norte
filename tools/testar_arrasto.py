#!/usr/bin/env python3
"""Arraste da lateral do Norte com mouse real do Xvfb e perfil temporário.

  python3 tools/testar_arrasto.py [binario] [--saida out/arrasto]
"""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from PIL import ImageChops
import testar_movimento as t


def configurar(perfil, inicio):
    def site(nome):
        return dict(id=nome, titulo=nome, url=inicio + "#" + nome)

    def pasta(nome, *filhos):
        return dict(id=nome, nome=nome, itens=list(filhos))

    arquivo = perfil / "Default/Preferences"
    prefs = json.loads(arquivo.read_text())
    prefs["navegador"]["janela"]["moldura"] = 0
    fixos = prefs["navegador"]["espacos"]["fixos"]
    fixos["Casa"] = [
        pasta("Estudos", site("Leitura")),
        pasta("Equipe", site("Pesquisa"), pasta("Mapas", site("Mundo")), site("Cidades")),
        pasta("Projetos"), pasta("Viagens"), site("Jornal"), site("Agenda")]
    fixos["favoritos:Casa"] = [site(n) for n in ("Norte", "Sul", "Oeste", "Leste")]
    arquivo.write_text(json.dumps(prefs))


def conferir(binario, modo, saida):
    def foto(nome):
        imagem = t.tela(0, 0, 192, 620)
        if saida:
            imagem.save(saida / f"{modo}-{nome}.png")
        return imagem

    def segurar(x, y):
        t.acao("move", x, y, espera=.04)
        t.acao("down", espera=.05)

    def soltar():
        t.acao("up", espera=.4)
        t.acao("move", 420, 355, espera=.1)

    def base_icone():
        # A seta da quarta pasta desce uma posição. O site não tem seta.
        px = t.tela(158, 251, 20, 68).load()
        return max((y for y in range(68) if any(
            px[x, y][1] > 90 for x in range(20))), default=-1)

    with t.paginas() as inicio, t.navegador(
            binario, modo, "x11", inicio, configurar=configurar):
        t.acao("move", 420, 355)
        antes = foto("inicio")
        segurar(80, 302)
        passos = t.acao("move", 80, 175, medir=base_icone, espera=.01)
        print(modo, "movimento", sorted(set(passos)), flush=True)
        foto("arrastando")
        t.acao("key-fast", "esc", espera=.3)
        soltar()
        cancelado = foto("cancelado")
        assert ImageChops.difference(antes.crop((5, 148, 184, 360)),
                                     cancelado.crop((5, 148, 184, 360))).getbbox() is None
        assert abs(passos[-1] - passos[0] - 35) <= 1, passos
        assert (len(set(passos)) > 2) == (modo != "reduzido"), passos
        segurar(80, 267)
        t.acao("move", 80, 175, espera=.21)
        soltar()
        foto("pasta")
        t.acao("click", 75, 232)
        foto("aberta")
        segurar(88, 267)
        t.acao("move", 88, 343, espera=.24)
        soltar()
        foto("site")
        segurar(36, 72)
        t.acao("move", 162, 72, espera=.21)
        soltar()
        foto("grade")

    arquivo = Path.home() / modo / "Default/Preferences"
    fixos = json.loads(arquivo.read_text())["navegador"]["espacos"]["fixos"]

    def ids(itens):
        return [x["id"] for x in itens]

    casa = fixos["Casa"]
    assert ids(casa) == ["Viagens", "Estudos", "Equipe", "Projetos", "Jornal", "Agenda"], ids(casa)
    assert ids(casa[2]["itens"]) == ["Mapas", "Cidades", "Pesquisa"], casa[2]
    assert ids(casa[2]["itens"][0]["itens"]) == ["Mundo"]
    assert ids(fixos["favoritos:Casa"]) == ["Sul", "Oeste", "Norte", "Leste"]
    assert ids(fixos["Rua"]) == ["pRua", "ViagemRua"]


def conferir_secoes(binario, saida):
    def preparar(perfil, inicio):
        configurar(perfil, inicio)
        arquivo = perfil / "Default/Preferences"
        prefs = json.loads(arquivo.read_text())
        fixos = prefs["navegador"]["espacos"]["fixos"]
        del fixos["favoritos:Casa"]
        fixos["Casa"] = [x for x in fixos["Casa"]
                         if x["id"] in ("Estudos", "Jornal", "Agenda")]
        arquivo.write_text(json.dumps(prefs))

    def arrastar(nome, y, x2, y2):
        t.acao("drag", 80, y, x2, y2, espera=.55)
        t.acao("move", 420, 355, espera=.1)
        if saida:
            t.tela(0, 0, 192, 420).save(saida / f"secoes-{nome}.png")
        assert t.tela(510, 320).getpixel((0, 0)) == t.FUNDO

    with t.paginas() as inicio, t.navegador(
            binario, "secoes", "x11", inicio, configurar=preparar):
        linha = 130 + t.divisor()
        # Agenda vira o primeiro favorito, sem perder o id. Jornal vai
        # para o fim da lista de abas, de onde volta para dentro de Estudos.
        arrastar("favorito", linha - 27, 38, 70)
        nova = 130 + t.divisor()
        assert 29 <= linha - nova <= 35, (linha, nova)
        # A faixa vazia abaixo de Nova aba pertence à lateral. Já o ponto
        # abaixo da janela de 820 px deve cancelar, sem desafixar o site.
        arrastar("fora", nova - 27, 77, 865)
        assert nova == 130 + t.divisor(), "Soltar fora da janela desafixou o site"
        arrastar("aba", nova - 27, 77, 355)
        linha = 130 + t.divisor()
        assert nova - linha == 35, (nova, linha)
        arrastar("pasta", linha + 58, 167, linha - 27)

    arquivo = Path.home() / "secoes/Default/Preferences"
    fixos = json.loads(arquivo.read_text())["navegador"]["espacos"]["fixos"]
    assert [x["id"] for x in fixos["favoritos:Casa"]] == ["Agenda"]
    assert [x["id"] for x in fixos["Casa"]] == ["Estudos"]
    filhos = fixos["Casa"][0]["itens"]
    assert [x["url"] for x in filhos] == [inicio + "#Jornal", inicio + "#Leitura"], filhos
    print("OK ao atravessar a divisória e usar a grade vazia")


def testar(binario, saida):
    pasta = Path(saida) if saida else None
    for modo in ("normal", "reduzido"):
        conferir(binario, modo, pasta)
    conferir_secoes(binario, pasta)


def main():
    src = Path(os.getenv("NAVEGADOR_SRC", "~/Work/navegador-chromium/src"))
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binario", type=Path, nargs="?", default=src / "out/release/chrome")
    parser.add_argument("--saida", type=Path)
    opcoes = parser.parse_args()
    binario = opcoes.binario.expanduser().resolve(strict=True)
    if opcoes.saida:
        opcoes.saida.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="norte-arrasto-") as pasta:
        ambiente = dict(PATH=os.environ["PATH"], HOME=pasta, XDG_RUNTIME_DIR=pasta,
                        LANG="C.UTF-8", XDG_SESSION_TYPE="x11", XDG_CURRENT_DESKTOP="Xvfb")
        resultado = subprocess.run([
            "xvfb-run", "-a", "-s", "-screen 0 1360x900x24 -nolisten tcp -noreset",
            "dbus-run-session", "--", sys.executable, "-c",
            "import sys, testar_arrasto as a; a.testar(*sys.argv[1:])", binario,
            opcoes.saida.resolve() if opcoes.saida else ""],
            env=ambiente, cwd=t.FERRAMENTAS, stderr=subprocess.PIPE, text=True)
        if resultado.returncode:
            sys.stderr.write(resultado.stderr)
            sys.exit(resultado.returncode)
    print("OK no arraste normal e com movimento reduzido")


if __name__ == "__main__":
    main()
