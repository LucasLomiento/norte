#!/usr/bin/env python3
"""Testa a interface do Norte em sessões virtuais com perfis e páginas temporários.

    python3 tools/testar_movimento.py [caminho/do/chrome]
    python3 tools/testar_movimento.py --wayland [caminho/do/chrome]

Precisa de dbus-run-session, xvfb-run, xauth e Pillow. O teste padrão usa
libXtst e Pillow com XCB. O de Wayland usa Sway dentro do Xvfb, grim e wtype.
"""

import argparse
from contextlib import contextmanager
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from io import BytesIO
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time

from PIL import Image, ImageGrab


FERRAMENTAS = Path(__file__).resolve().parent
FUNDO = (36, 49, 65)
DESTINO = (38, 90, 75)
SINAL = (121, 67, 84)


def preparar(perfil, inicio, mostrar_na_borda):
    def site(id):
        return dict(id=id, titulo=id, url=inicio)

    espacos = [dict(id=nome, nome=nome, cor=cor)
               for nome, cor in [("Casa", "azul"), ("Rua", "laranja"),
                                 ("Parque", "verde")]]
    fixos = {}
    for espaco in espacos:
        nome = espaco["id"]
        fixos[nome] = [dict(id="p" + nome, nome="Projetos",
                            itens=[site(nome + str(i)) for i in range(3)]),
                       site("Viagem" + nome)]
    dados = dict(ativo="Casa", lista=espacos, fixos=fixos)
    prefs = dict(navegador=dict(espacos=dados, janela=dict(botoes=False),
                                lateral=dict(mostrar_na_borda=mostrar_na_borda)))
    (perfil / "Default").mkdir(parents=True)
    (perfil / "Default/Preferences").write_text(json.dumps(prefs))


class Pagina(SimpleHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/lenta":
            time.sleep(1.6)
            self.path = "/destino.html"
        super().do_GET()


@contextmanager
def paginas():
    # A prévia só abre links HTTP(S). O servidor enxerga apenas as duas
    # páginas, em pasta separada dos perfis temporários.
    pasta = Path.home() / "paginas"
    pasta.mkdir(exist_ok=True)
    (pasta / "inicio.html").write_text("""
        <style>body {background:#243141}
        a {position:absolute;top:110px;left:50px;width:150px;height:80px}</style>
        <a href="inicio.html">Primeiro</a>
        <a style="left:260px" href="destino.html">Segundo</a>
        <a style="top:245px" href="lenta">Carregamento lento</a>
        <script>onkeydown = e => {
          if (e.key == "m") window.origemDaPrevia = true;
          if (e.key == "q" && window.origemDaPrevia)
            document.body.style.background = "#794354";
          if (e.key == "r") document.body.style.background = "#243141";
        }</script>""")
    (pasta / "destino.html").write_text('<body style="background:#265a4b">')
    servir = partial(Pagina, directory=pasta)
    with ThreadingHTTPServer(("127.0.0.1", 0), servir) as servidor:
        thread = threading.Thread(target=servidor.serve_forever, daemon=True)
        thread.start()
        try:
            yield f"http://127.0.0.1:{servidor.server_port}/inicio.html"
        finally:
            servidor.shutdown()
            thread.join()


def tela(x, y, largura=1, altura=1):
    return ImageGrab.grab(bbox=(x, y, x + largura, y + altura),
                          xdisplay=os.environ["DISPLAY"])


def divisor(imagem=None):
    # A linha horizontal de um pixel entre os fixados e as abas. Na
    # lateral flutuante o fundo sob o vidro varia ao longo da linha.
    p = (imagem if imagem is not None else tela(0, 130, 180, 290)).load()
    for y in range(1, 289):
        if all(p[x, y][1] > max(p[x, y - 1][1], p[x, y + 1][1]) + 8
               for x in (30, 45, 119, 162)):
            return y
    raise AssertionError("Sumiu o divisor dos fixados")


def icone():
    # A primeira pasta tem a mesma posição nos três espaços em repouso.
    p = tela(0, 102, 48, 27).load()
    for x in range(48):
        if any(p[x, y][1] - p[3, 0][1] > 40 for y in range(27)):
            return x
    raise AssertionError("A lista ficou invisível durante a troca de espaço")


def largura():
    linha = tela(0, 500, 350)
    return next(x for x in range(350) if linha.getpixel((x, 0)) == FUNDO)


def altura():
    coluna = tela(825, 0, 1, 150)
    return next(y for y in range(150) if coluna.getpixel((0, y)) == FUNDO)


def aviso():
    linha = tela(350, 777, 650)
    fundo = linha.getpixel((0, 0))
    xs = [x for x in range(650) if linha.getpixel((x, 0)) != fundo]
    return 350 + (xs[0] + xs[-1]) // 2 if xs else None


def acao(*args, medir=None, espera=.32):
    # Amostrar enquanto xt.py ainda está mandando as teclas ou o clique.
    valores = [medir()] if medir else []
    comando = [sys.executable, FERRAMENTAS / "xt.py", *map(str, args)]
    with subprocess.Popen(comando) as processo:
        if medir:
            fim = time.monotonic() + .55
            while time.monotonic() < fim:
                valores.append(medir())
                time.sleep(.01)
        # O arraste do xt.py tem 24 movimentos e uma pausa antes de soltar.
        if processo.wait(timeout=7 if args[0] == "drag" else 3):
            raise RuntimeError(f"Falha ao executar {comando}")
    time.sleep(espera)
    if medir:
        valores.append(medir())
    return valores


def conferir(reduzido):
    def transicao(medida, *args):
        valores = acao(*args, medir=medida)
        assert valores == sorted(valores, reverse=valores[0] > valores[-1]), valores
        passos = len(set(valores))
        assert passos >= 2 and (passos == 2) == reduzido, valores
        return valores[-1] - valores[0]

    assert transicao(divisor, "click", 65, 115) == 3 * 35
    assert transicao(divisor, "click", 65, 115) == -3 * 35
    # O realce do nome do espaço cria uma camada translúcida. Inclua o
    # título realçado na verificação dos avisos de pintura do Chromium.
    acao("click", 56, 24)
    acao("key", "Escape")
    acao("move", 500, 450)
    for tecla, sentido in [("Left", -1), ("Right", 1)]:
        xs = acao("key", "ctrl+alt+" + tecla, medir=icone)
        deslocamentos = [(x - xs[0]) * sentido for x in xs]
        assert min(deslocamentos) >= -1 and xs[0] == xs[-1], xs
        assert (max(deslocamentos) > 1) == (not reduzido), xs

    alto, esquerda = altura(), largura()
    assert transicao(altura, "key", "ctrl+shift+s") < -30
    acao("move", 500, 1, espera=0)
    acao("move", 500, 34, espera=.6)
    assert tela(500, 34).getpixel((0, 0)) != FUNDO, "A barra fugiu do ponteiro"
    acao("move", 500, 450, espera=.55)
    assert tela(500, 34).getpixel((0, 0)) == FUNDO, "A barra ficou presa"
    assert transicao(altura, "key", "ctrl+shift+s") > 30
    assert (altura(), largura()) == (alto, esquerda)

    # A segunda tecla chega quando a lateral ainda está recolhendo.
    acao("key-fast", "ctrl+alt+c", "ctrl+alt+c", espera=.55)
    assert (altura(), largura()) == (alto, esquerda), "Modo foco ficou pela metade"

    # No modo reduzido, encerrar o recolhimento com o ponteiro ainda na
    # largura antiga da lateral podia reabri-la e derrubar o Norte.
    acao("move", 25, 795)
    assert transicao(largura, "key", "ctrl+s") < -100
    acao("move", 500, 450)
    acao("move", 1, 300, espera=.42)
    assert largura() > 100, "A lateral não abriu na primeira aproximação"
    acao("move", 500, 450, espera=.65)
    assert largura() < 10, "A lateral ficou presa"

    # Um ponto liso do cartão permite detectar a transição de opacidade.
    def fundo_do_painel():
        return tela(550, 350).getpixel((0, 0))

    abrir = acao("key", "ctrl+shift+f", medir=fundo_do_painel)
    fechar = acao("key", "esc", medir=fundo_do_painel)
    assert abrir[0] == fechar[-1] == FUNDO, "Painel ficou sobre a página"
    assert abrir[-1] == fechar[0] != FUNDO, "Painel de memória não abriu"
    for cores in (abrir, fechar):
        assert (len(set(cores)) == 2) == reduzido, cores

    acao("key", "ctrl+t", espera=.6)
    assert aviso() is None, "Aviso de link numa aba vazia"
    acao("key", "ctrl+w", espera=.6)
    assert tela(500, 450).getpixel((0, 0)) == FUNDO, "Não voltou à página inicial"
    acao("click", 100, 200, 2)
    assert aviso() is not None, "Faltou o aviso de aba nova"
    acao("key", "ctrl+alt+Left")
    assert aviso() is None, "O aviso seguiu para outro espaço"
    acao("key", "ctrl+alt+Right")
    acao("click", 100, 200, 2)
    acao("click", 300, 200, 2)
    assert aviso() in range(638, 643), "Aviso fora do centro"
    assert transicao(largura, "key", "ctrl+s") > 100
    centro = (largura() + 1277) // 2
    assert aviso() in range(centro - 2, centro + 3), "Aviso deslocado ao reabrir a lateral"
    acao("click", centro, 777)
    assert tela(500, 450).getpixel((0, 0)) == DESTINO, "Não foi pro último link"
    acao("key", "ctrl+1")
    assert aviso() is None, "Aviso de outra aba"

    # Transformar uma prévia em aba e em divisão. Ao fechar, o teclado
    # precisa voltar à mesma aba, mesmo se outra tiver o mesmo endereço.
    acao("key", "m")
    for x in (1160, 1130):
        acao("click", 490, 200, 1, "shift", espera=.55)
        assert tela(800, 480).getpixel((0, 0)) == DESTINO, "Prévia não abriu"
        acao("click", x, 94)
        assert tela(1040, 480).getpixel((0, 0)) == DESTINO
        assert tela(440, 480).getpixel((0, 0)) == (FUNDO if x == 1130 else DESTINO)
        acao("key", "ctrl+w")
        acao("key", "q")
        assert tela(700, 450).getpixel((0, 0)) == SINAL, "Foco não voltou à origem"
        acao("key", "r")
        assert tela(700, 450).getpixel((0, 0)) == FUNDO

    # O arco de carga continua visível, mas fica parado no modo reduzido.
    y_icone = 130 + divisor() + 8

    def icone_da_aba():
        return tela(10, y_icone, 28, 26).tobytes()

    antes = icone_da_aba()
    acao("click", 290, 324, espera=.3)
    amostras = set()
    fim = time.monotonic() + .6
    while time.monotonic() < fim:
        amostras.add(icone_da_aba())
        time.sleep(.02)
    assert antes not in amostras, "Sumiu o indicador de carga da aba"
    assert (len(amostras) == 1) == reduzido, "Movimento incorreto no ícone da aba"
    fim = time.monotonic() + 4
    while tela(700, 450).getpixel((0, 0)) != DESTINO:
        if time.monotonic() > fim:
            raise AssertionError("A página lenta não terminou de carregar")
        time.sleep(.05)


@contextmanager
def processo(comando):
    with subprocess.Popen(comando) as filho:
        try:
            yield filho
        finally:
            if filho.poll() is None:
                filho.terminate()
                try:
                    filho.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    filho.kill()


@contextmanager
def navegador(binario, modo, plataforma, inicio, *, configurar=None, opcoes=()):
    perfil = Path.home() / modo
    preparar(perfil, inicio, mostrar_na_borda=modo != "somente-atalho")
    if configurar:
        configurar(perfil, inicio)
    tamanho = "626,420" if modo == "compacto" else "1280,820"
    print("Testando", modo, flush=True)
    comando = [
        binario, f"--ozone-platform={plataforma}", f"--user-data-dir={perfil}",
        "--window-position=0,0", f"--window-size={tamanho}", "--test-type",
        "--force-dark-mode", "--disable-gpu", "--no-first-run", "--disable-sync",
        "--no-default-browser-check", "--disable-background-networking",
        "--disable-component-update", "--no-proxy-server",
        "--host-resolver-rules=MAP * ~NOTFOUND, EXCLUDE 127.0.0.1",
        "--password-store=basic"]
    if plataforma == "x11":
        comando.append("--force-device-scale-factor=1")
    if modo == "reduzido":
        comando.append("--force-prefers-reduced-motion")
    comando.extend(opcoes)
    comando.append(inicio)
    with processo(comando) as norte:
        fim = time.monotonic() + 12
        while True:
            imagem = tela(0, 0, 600, 500) if plataforma == "x11" else captura_wayland()
            if imagem.getpixel((500, 318)) == FUNDO:
                break
            if norte.poll() is not None or time.monotonic() > fim:
                raise RuntimeError("O Norte não abriu a página de teste")
            time.sleep(.1)
        time.sleep(.6)
        yield norte
        if plataforma == "x11":
            acao("key", "ctrl+shift+w")
        else:
            tecla_wayland("w", shift=True)
        if norte.wait(timeout=5):
            raise RuntimeError("O Norte não encerrou normalmente")


def conferir_janela_pequena():
    def selecionado(y):
        # Traço de destaque na borda esquerda do ícone escolhido.
        r, _, b = tela(21, y).getpixel((0, 0))
        return b - r > 100

    acao("key", "ctrl+comma")
    assert selecionado(78), "O início do menu de Configurações ficou de fora"
    acao("click", 39, 344)
    assert selecionado(344), "A última opção do menu ficou inacessível"
    acao("click", 596, 69)
    assert tela(500, 318).getpixel((0, 0)) == FUNDO, "O X ficou fora da janela"
    acao("key", "ctrl+shift+f")
    acao("click", 548, 191)
    assert selecionado(154), "O botão Configurar da Memória ficou inacessível"
    acao("key", "esc")
    assert tela(500, 318).getpixel((0, 0)) == FUNDO


def conferir_menu_da_divisao(binario):
    # Cada coluna tem a cor de fundo da página, com uma faixa entre duas
    # vizinhas. Confirme a quantidade real antes de abrir o menu da aba.
    def colunas():
        faixa = tela(210, 561, 1050, 1).load()
        return 1 + sum(faixa[x - 1, 0] != FUNDO and faixa[x, 0] == FUNDO
                       for x in range(1, 1050))

    with paginas() as inicio, navegador(
            binario, "divisao", "x11", inicio,
            opcoes=[inicio + "#" + str(i) for i in range(3)]) as norte:
        y = 130 + divisor() + 23
        for n in (2, 3, 4):
            acao("key", "ctrl+1")
            for i in range(1, n):
                acao("click", 65, y + 35 * i, 1, "ctrl")
            acao("key", "ctrl+alt+v", espera=.6)
            assert colunas() == n, f"Não abriu {n} painéis"
            # Na 158, só montar o submenu de som encerrava o navegador
            # com mais de duas abas na divisão.
            acao("click", 13, y, 3)
            assert norte.poll() is None, f"O menu encerrou o Norte com {n} painéis"
            assert tela(236, y + 10).getpixel((0, 0)) != FUNDO, "Menu não abriu"
            acao("key", "Escape")
            assert tela(236, y + 10).getpixel((0, 0)) == FUNDO, "Menu não fechou"
            assert colunas() == n, "Abrir o menu alterou a divisão"
            acao("key", "ctrl+alt+u", espera=.5)
            assert colunas() == 1, "A divisão não foi desfeita"
            print("OK menu com", n, "painéis", flush=True)


def conferir_mouse_espacos(binario):
    # O X11 numera os botões de voltar e avançar como 8 e 9.
    voltar, avancar = 8, 9

    def conferir_pagina(cor):
        atual = tela(620, 411).getpixel((0, 0))
        assert atual == cor, (atual, cor)

    def clicar(botao, cor, *teclas, x=620, y=411):
        acao("click", x, y, botao, *teclas)
        conferir_pagina(cor)

    with paginas() as inicio, navegador(binario, "mouse", "x11", inicio):
        # Uma cor por espaço. Casa tem também uma página no histórico.
        acao("click", 490, 200, espera=.5)
        conferir_pagina(DESTINO)
        clicar(voltar, FUNDO)
        clicar(avancar, DESTINO)
        for cor in (SINAL, FUNDO):
            acao("key-fast", "ctrl+alt+Right", espera=.5)
            acao("click", 68, 130 + divisor() - 27, espera=.5)
            acao("move", 620, 411, espera=.1)
            if cor == SINAL:
                acao("key-fast", "m", "q")
            conferir_pagina(cor)

        clicar(avancar, DESTINO, "alt")  # Parque → Casa
        clicar(voltar, FUNDO, "alt")     # Casa → Parque
        clicar(voltar, SINAL, "alt", x=82, y=355)  # Uma só troca na lateral
        clicar(avancar, FUNDO, x=82, y=355)
        clicar(voltar, SINAL, "alt", x=520, y=25)
        acao("key", "ctrl+s")
        acao("move", 620, 411)
        # Soltar Alt primeiro não pode voltar no histórico de Casa.
        acao("key-down", "alt", espera=.03)
        acao("down", voltar, espera=.03)
        acao("key-up", "alt", espera=.03)
        acao("up", voltar)
        conferir_pagina(DESTINO)
        clicar(voltar, FUNDO)
        clicar(avancar, DESTINO)
    print("OK nos botões laterais com e sem Alt", flush=True)


def testar_x11(binario):
    for modo in ("normal", "reduzido", "somente-atalho", "compacto"):
        with paginas() as inicio, navegador(binario, modo, "x11", inicio):
            if modo == "compacto":
                conferir_janela_pequena()
            elif modo == "somente-atalho":
                acao("key", "ctrl+s")
                for x in (1, 0):
                    acao("move", 500, 450)
                    acao("move", x, 300, espera=.7)
                    assert largura() < 10, "A borda abriu a lateral desativada"
                acao("key", "ctrl+s")
                assert largura() > 100, "O atalho deixou de abrir a lateral"
            else:
                conferir(modo == "reduzido")
    conferir_menu_da_divisao(binario)
    conferir_mouse_espacos(binario)


def captura_wayland():
    return Image.open(BytesIO(subprocess.check_output(["grim", "-t", "ppm", "-"])))


def tecla_wayland(tecla, shift=False):
    comando = ["wtype", "-s", "120", "-M", "ctrl"]
    if shift:
        comando.extend(["-M", "shift"])
    comando.extend(["-s", "30", "-k", tecla, "-s", "30"])
    if shift:
        comando.extend(["-m", "shift"])
    subprocess.run([*comando, "-m", "ctrl"], check=True)


def testar_bordas(inicio):
    def sway(*args):
        subprocess.run(["swaymsg", "-q", *map(str, args)], check=True)

    def mover(x, y, espera=.48):
        sway("seat", "seat0", "cursor", "set", x, y)
        time.sleep(espera)

    mover(420, 320)
    tecla_wayland("s")
    time.sleep(.5)
    # Com uma única aba o Chromium entregava o gesto ao compositor e a
    # janela inteira sumia no Wayland. Conferir a página e a linha em voo,
    # inclusive ao passar pelo título do espaço no alto da lateral.
    print("Testando a última aba na lateral flutuante", flush=True)

    def arrastar_ultima(cor):
        mover(1, 230)
        imagem = captura_wayland()
        y = 130 + divisor(imagem.crop((0, 130, 180, 420))) + 23
        # O warp do swaymsg não envia o movimento com o botão segurado.
        # Mandar o gesto inteiro pelo mouse do Xvfb que hospeda o Sway.
        acao("move", 72, y, espera=.12)
        acao("down", espera=.08)
        try:
            acao("move", 74, y + 26, espera=.1)
            acao("move", 74, 383)
            durante = captura_wayland()
            assert durante.getpixel((585, 350)) == cor, "Sumiu a janela ao puxar a última aba"
            assert durante.getpixel((132, 383))[1] > imagem.getpixel((132, 383))[1] + 8, (
                "A última aba não acompanhou o ponteiro")
            acao("move", 74, 24)
            assert captura_wayland().getpixel((585, 350)) == cor, "Sumiu no topo da lateral"
            acao("move", 74, y)
        finally:
            acao("up")
        mover(420, 320, .8)
        assert captura_wayland().getpixel((120, 480)) == cor, "Lateral presa após o arraste"

    def trocar_espaco(direcao):
        subprocess.run(["wtype", "-M", "ctrl", "-M", "alt", "-s", "40",
                        "-k", direcao, "-m", "alt", "-m", "ctrl"], check=True)
        time.sleep(.75)

    arrastar_ultima(FUNDO)
    # Repetir o gesto nos dois sentidos com uma página diferente em cada
    # espaço. A aba do outro espaço não pode acompanhar nem perder seu estado.
    print("Testando a última aba com outro espaço ocupado", flush=True)
    trocar_espaco("Right")
    tecla_wayland("l")
    destino = inicio.replace("inicio.html", "destino.html")
    subprocess.run(["wtype", "-s", "140", destino, "-k", "Return"], check=True)
    time.sleep(.65)
    assert captura_wayland().getpixel((585, 350)) == DESTINO, "Não abriu o segundo espaço"
    trocar_espaco("Left")
    arrastar_ultima(FUNDO)
    trocar_espaco("Right")
    arrastar_ultima(DESTINO)
    trocar_espaco("Left")
    assert captura_wayland().getpixel((585, 350)) == FUNDO, "Mudou o primeiro espaço"
    tecla_wayland("s", shift=True)
    time.sleep(.5)
    # A escala muda com a janela aberta. Em 200% e 100% o buffer tem
    # os mesmos 1280 × 820 pixels, mas a área lógica muda pela metade.
    for escala in (1, 1.25, 1.5, 2, 1):
        print(f"Testando escala de {escala:.0%}", flush=True)
        sway("output", "*", "scale", escala)
        time.sleep(.7)
        tela_atual = captura_wayland()
        assert tela_atual.getpixel((1220, 760)) == FUNDO, "Janela encolheu"
        assert tela_atual.getpixel((1, 480)) != FUNDO, "Borda esquerda cortada"
        assert tela_atual.getpixel((760, 1)) != FUNDO, "Borda superior cortada"
        mover(1, 230)
        assert captura_wayland().getpixel((120, 480)) != FUNDO, "Lateral não abriu"
        mover(420, 320, .65)
        assert captura_wayland().getpixel((120, 480)) == FUNDO, "Lateral não fechou"
        mover(420, 1, .06)
        mover(420, 32)
        assert captura_wayland().getpixel((760, 32)) != FUNDO, "Barra não abriu"
        mover(420, 320, .65)
        assert captura_wayland().getpixel((760, 32)) == FUNDO, "Barra não fechou"

    # Com duas janelas lado a lado, a entrada na borda pode vir sem
    # movimento. A saída para a outra janela deve respeitar a folga.
    print("Testando duas janelas", flush=True)
    tecla_wayland("n")
    time.sleep(1)
    mover(890, 440)
    assert captura_wayland().getpixel((890, 440)) != FUNDO, "Faltou a segunda janela"
    mover(1, 305)
    assert captura_wayland().getpixel((120, 480)) != FUNDO, "A lateral exigiu outro movimento"
    mover(890, 440, .9)
    assert captura_wayland().getpixel((120, 480)) == FUNDO, "Lateral presa ao sair"
    mover(420, 1, .06)
    mover(420, 32)
    assert captura_wayland().getpixel((420, 32)) != FUNDO, "A barra não abriu"
    mover(890, 440, .9)
    assert captura_wayland().getpixel((420, 32)) == FUNDO, "Barra presa ao sair"

    # O foco pode voltar antes do ponteiro. Deixe um vão à esquerda da
    # primeira janela e separe as duas entradas, sem teletransportar o mouse
    # junto com o foco. A lateral precisa continuar aberta sem outro evento.
    print("Testando volta do sistema para a lateral", flush=True)
    sway("mouse_warping", "none")
    sway("gaps", "left", "current", "set", 8)
    sway("focus", "left")
    mover(410, 325)
    tecla_wayland("s", shift=True)
    time.sleep(.35)
    tecla_wayland("l")
    time.sleep(.2)
    mover(9, 390, .35)
    assert captura_wayland().getpixel((120, 480)) != FUNDO, "A lateral não abriu no vão"
    mover(2, 390, .04)
    sway("focus", "right")
    time.sleep(.1)
    assert captura_wayland().getpixel((120, 480)) != FUNDO, "Recolheu ao perder o foco"
    sway("focus", "left")
    time.sleep(.04)
    mover(75, 239, .82)
    assert captura_wayland().getpixel((120, 480)) != FUNDO, "Recolheu na volta do ponteiro"

    # O botão de nova aba precisa receber o clique acima da página.
    sway("seat", "seat0", "cursor", "press", "button1")
    sway("seat", "seat0", "cursor", "release", "button1")
    time.sleep(.55)
    assert captura_wayland().getpixel((480, 550)) != FUNDO, "Clique não abriu nova aba"
    tecla_wayland("w")
    mover(410, 325, .9)
    imagem = captura_wayland()
    assert imagem.getpixel((480, 550)) == FUNDO, "Não voltou à página"
    assert imagem.getpixel((120, 480)) == FUNDO, "Lateral presa ao voltar à página"
    sway("focus", "right")
    tecla_wayland("w", shift=True)
    time.sleep(.5)


def testar_wayland(binario):
    pasta = Path(os.environ["XDG_RUNTIME_DIR"])
    config = pasta / "sway.conf"
    config.write_text("xwayland disable\noutput * mode 1280x820\n"
                      "default_border none\nfocus_follows_mouse no\n"
                      "seat seat0 fallback true\n")
    with processo(["sway", "-c", config]) as sway:
        fim = time.monotonic() + 8
        while True:
            ipc = next(pasta.glob(f"sway-ipc.*.{sway.pid}.sock"), None)
            display = next((p for p in pasta.glob("wayland-*") if p.is_socket()), None)
            if ipc and display:
                break
            if sway.poll() is not None or time.monotonic() > fim:
                raise RuntimeError("O Sway de teste não iniciou")
            time.sleep(.05)
        os.environ.update(SWAYSOCK=str(ipc), WAYLAND_DISPLAY=display.name)
        subprocess.run(["dbus-update-activation-environment", "WAYLAND_DISPLAY"], check=True)
        with paginas() as inicio, navegador(binario, "wayland", "wayland", inicio):
            testar_bordas(inicio)


def conferir_resultado(resultado):
    if resultado.returncode:
        sys.stderr.write(resultado.stderr)
        sys.exit(resultado.returncode)
    # O Chromium promove alguns CHECKs a fatais só nas próximas versões.
    # Enquanto isso a janela pode fechar com sucesso mesmo com o erro.
    for linha in resultado.stderr.splitlines():
        if "] Check failed:" in linha or ":FATAL:" in linha:
            sys.exit(linha)


def main():
    src = Path(os.getenv("NAVEGADOR_SRC", "~/Work/navegador-chromium/src"))
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("binario", type=Path, nargs="?", default=src / "out/release/chrome")
    parser.add_argument("--wayland", action="store_true", help="testar bordas e escala no Sway")
    args = parser.parse_args()
    binario = args.binario.expanduser().resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix="norte-movimento-") as pasta:
        # Começar sem os sockets, o perfil ou os diretórios XDG da sessão real.
        ambiente = dict(PATH=os.environ["PATH"], LANG=os.getenv("LANG", "C.UTF-8"),
                        HOME=pasta, XDG_RUNTIME_DIR=pasta, NAVEGADOR_VIDRO="1")
        if args.wayland:
            # O backend X11 do Sway fornece um mouse virtual. O Norte se
            # conecta ao Sway por Wayland e o Xwayland fica desligado.
            ambiente.update(XDG_SESSION_TYPE="wayland", XDG_CURRENT_DESKTOP="sway",
                            WLR_BACKENDS="x11", WLR_X11_OUTPUTS="1",
                            WLR_RENDERER="pixman", LIBGL_ALWAYS_SOFTWARE="1")
            teste = "testar_wayland"
        else:
            ambiente.update(XDG_SESSION_TYPE="x11", XDG_CURRENT_DESKTOP="Xvfb")
            teste = "testar_x11"
        resultado = subprocess.run([
            "xvfb-run", "-a", "-s", "-screen 0 1360x900x24 -nolisten tcp -noreset",
            "dbus-run-session", "--", sys.executable, "-c",
            f"import sys, testar_movimento as t; t.{teste}(sys.argv[1])", binario],
            env=ambiente, cwd=FERRAMENTAS, stderr=subprocess.PIPE, text=True)
        conferir_resultado(resultado)
    print("OK no Wayland" if args.wayland else "OK nos quatro modos do X11 e nas divisões")


if __name__ == "__main__":
    main()
