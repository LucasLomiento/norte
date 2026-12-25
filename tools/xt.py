#!/usr/bin/env python3
"""Mouse e teclado de verdade num servidor X (Xvfb) via XTest, sem tocar na
sessão Wayland do usuário.

  DISPLAY=:77 xt.py move X Y
  DISPLAY=:77 xt.py click X Y [1|2|3|8|9] [shift+ctrl...]  (8 = voltar, 9 = avançar)
  DISPLAY=:77 xt.py drag X1 Y1 X2 Y2   (arrasta com o botão esquerdo)
  DISPLAY=:77 xt.py down|up [botão]    (botão esquerdo por padrão)
  DISPLAY=:77 xt.py key-down|key-up alt
  DISPLAY=:77 xt.py scroll X Y up|down|left|right [n]
  DISPLAY=:77 xt.py key ctrl+comma ctrl+alt+Right
  DISPLAY=:77 xt.py key-fast ctrl+alt+c ctrl+alt+c  (interrompe a animação)
  DISPLAY=:77 xt.py type "texto"   (acentos e japonês também: a letra que não
                                   tem tecla vai numa tecla sobrando, como o
                                   xdotool faz)
"""

import ctypes
import sys
import time

x11 = ctypes.CDLL("libX11.so.6")
xtst = ctypes.CDLL("libXtst.so.6")
x11.XOpenDisplay.restype = ctypes.c_void_p
x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
x11.XStringToKeysym.restype = ctypes.c_ulong
x11.XStringToKeysym.argtypes = [ctypes.c_char_p]
x11.XKeysymToKeycode.restype = ctypes.c_ubyte
x11.XKeysymToKeycode.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
x11.XFlush.argtypes = [ctypes.c_void_p]
x11.XSync.argtypes = [ctypes.c_void_p, ctypes.c_int]
xtst.XTestFakeMotionEvent.argtypes = [ctypes.c_void_p, ctypes.c_int,
                                      ctypes.c_int, ctypes.c_int,
                                      ctypes.c_ulong]
xtst.XTestFakeButtonEvent.argtypes = [ctypes.c_void_p, ctypes.c_uint,
                                      ctypes.c_int, ctypes.c_ulong]
xtst.XTestFakeKeyEvent.argtypes = [ctypes.c_void_p, ctypes.c_uint,
                                   ctypes.c_int, ctypes.c_ulong]
x11.XDisplayKeycodes.argtypes = [ctypes.c_void_p,
                                 ctypes.POINTER(ctypes.c_int),
                                 ctypes.POINTER(ctypes.c_int)]
x11.XGetKeyboardMapping.restype = ctypes.POINTER(ctypes.c_ulong)
x11.XGetKeyboardMapping.argtypes = [ctypes.c_void_p, ctypes.c_ubyte,
                                    ctypes.c_int,
                                    ctypes.POINTER(ctypes.c_int)]
x11.XChangeKeyboardMapping.argtypes = [ctypes.c_void_p, ctypes.c_int,
                                       ctypes.c_int,
                                       ctypes.POINTER(ctypes.c_ulong),
                                       ctypes.c_int]
x11.XFree.argtypes = [ctypes.c_void_p]

d = x11.XOpenDisplay(None)
if not d:
    sys.exit("sem display")

NOMES = {"ctrl": "Control_L", "shift": "Shift_L", "alt": "Alt_L",
         "super": "Super_L", "enter": "Return", "esc": "Escape",
         "comma": "comma", "space": "space", "tab": "Tab",
         "backspace": "BackSpace", "del": "Delete"}


def flush():
    x11.XSync(d, 0)


def mover(x, y):
    xtst.XTestFakeMotionEvent(d, -1, x, y, 0)
    flush()
    time.sleep(0.08)


def botao(b):
    xtst.XTestFakeButtonEvent(d, b, 1, 0)
    flush()
    time.sleep(0.05)
    xtst.XTestFakeButtonEvent(d, b, 0, 0)
    flush()
    time.sleep(0.1)


def keycode(nome):
    sym = x11.XStringToKeysym(NOMES.get(nome.lower(), nome).encode())
    if not sym:
        sys.exit(f"tecla desconhecida: {nome}")
    return x11.XKeysymToKeycode(d, sym)


def combo(texto, rapido=False):
    codigos = [keycode(t) for t in texto.split("+")]
    for c in codigos:
        xtst.XTestFakeKeyEvent(d, c, 1, 0)
        flush()
        time.sleep(.005 if rapido else .03)
    for c in reversed(codigos):
        xtst.XTestFakeKeyEvent(d, c, 0, 0)
        flush()
        time.sleep(.005 if rapido else .03)
    time.sleep(.045 if rapido else .15)


def tecla_sobrando():
    """Uma tecla sem símbolo nenhum no mapa do teclado."""
    minimo, maximo = ctypes.c_int(), ctypes.c_int()
    x11.XDisplayKeycodes(d, ctypes.byref(minimo), ctypes.byref(maximo))
    por = ctypes.c_int()
    n = maximo.value - minimo.value + 1
    mapa = x11.XGetKeyboardMapping(d, minimo.value, n, ctypes.byref(por))
    achada = None
    for i in range(n - 1, -1, -1):
        if all(mapa[i * por.value + j] == 0 for j in range(por.value)):
            achada = minimo.value + i
            break
    x11.XFree(mapa)
    return achada


def letra_qualquer(ch, tecla):
    """Digita `ch` pondo o símbolo dele na `tecla` sobrando."""
    cp = ord(ch)
    simbolo = (ctypes.c_ulong * 1)(cp if cp < 0x100 else 0x01000000 + cp)
    x11.XChangeKeyboardMapping(d, tecla, 1, simbolo, 1)
    flush()
    time.sleep(0.12)
    xtst.XTestFakeKeyEvent(d, tecla, 1, 0)
    flush()
    time.sleep(0.03)
    xtst.XTestFakeKeyEvent(d, tecla, 0, 0)
    flush()
    time.sleep(0.08)


args = sys.argv[1:]
cmd = args[0]
if cmd == "move":
    mover(int(args[1]), int(args[2]))
elif cmd in ("down", "up"):
    b = int(args[1]) if len(args) > 1 else 1
    xtst.XTestFakeButtonEvent(d, b, int(cmd == "down"), 0)
    flush()
elif cmd in ("key-down", "key-up"):
    xtst.XTestFakeKeyEvent(d, keycode(args[1]), int(cmd == "key-down"), 0)
    flush()
elif cmd == "click":
    mover(int(args[1]), int(args[2]))
    # Teclas seguradas durante o clique (ex.: "shift" ou "ctrl+shift").
    segurar = [keycode(t) for t in args[4].split("+")] if len(args) > 4 else []
    for c in segurar:
        xtst.XTestFakeKeyEvent(d, c, 1, 0)
        flush()
        time.sleep(0.03)
    botao(int(args[3]) if len(args) > 3 else 1)
    for c in reversed(segurar):
        xtst.XTestFakeKeyEvent(d, c, 0, 0)
        flush()
        time.sleep(0.03)
elif cmd == "drag":
    # Aperta em X1 Y1, anda em passos até X2 Y2, segura um instante e solta.
    x1, y1, x2, y2 = (int(v) for v in args[1:5])
    mover(x1, y1)
    time.sleep(0.15)
    xtst.XTestFakeButtonEvent(d, 1, 1, 0)
    flush()
    time.sleep(0.15)
    for i in range(1, 25):
        mover(x1 + (x2 - x1) * i // 24, y1 + (y2 - y1) * i // 24)
        time.sleep(0.03)
    time.sleep(0.4)
    xtst.XTestFakeButtonEvent(d, 1, 0, 0)
    flush()
elif cmd == "scroll":
    mover(int(args[1]), int(args[2]))
    b = {"up": 4, "down": 5, "left": 6, "right": 7}[args[3]]
    for _ in range(int(args[4]) if len(args) > 4 else 1):
        botao(b)
elif cmd in ("key", "key-fast"):
    for c in args[1:]:
        combo(c, rapido=cmd == "key-fast")
elif cmd == "type":
    ESPECIAIS = {" ": "space", ".": "period", "/": "slash", "-": "minus",
                 ":": "shift+semicolon", "_": "shift+minus", "=": "equal",
                 "?": "shift+slash"}
    sobrando = None
    for ch in args[1]:
        if ch in ESPECIAIS:
            combo(ESPECIAIS[ch])
        elif ch.isascii() and ch.isalnum():
            combo("shift+" + ch if ch.isupper() else ch)
        else:
            if sobrando is None:
                sobrando = tecla_sobrando()
                if sobrando is None:
                    sys.exit("sem tecla sobrando pra digitar " + ch)
            letra_qualquer(ch, sobrando)
    if sobrando is not None:
        nada = (ctypes.c_ulong * 1)(0)
        x11.XChangeKeyboardMapping(d, sobrando, 1, nada, 1)
        flush()
else:
    sys.exit(__doc__)
