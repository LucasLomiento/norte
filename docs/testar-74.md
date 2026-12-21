# Conferir o Norte 158.0.8127.107-74 no Linux

## Barra superior

Abra uma página com o topo bem visível. Use `Ctrl+Shift+S` para recolher a barra e repita o atalho para fixá-la. A página deve acompanhar a borda inferior da barra.

Estes três recortes vêm da mesma abertura, com uma página fictícia em um servidor HTTP local.

**Antes do atalho**

![Barra recolhida e página no topo](imagens/barra-74-inicio.webp)

**Durante a abertura**

![Barra parcialmente visível e página acompanhando o movimento](imagens/barra-74-meio.webp)

**No fim do movimento**

![Barra visível acima da página](imagens/barra-74-fim.webp)

## Interações

- Pressione `Ctrl+Alt+C` duas vezes seguidas. As duas barras devem retornar ao estado inicial.
- Clique em uma pasta e repita o clique antes de terminar a animação. A seta e os itens devem voltar juntos.
- Com movimento reduzido, posicione o ponteiro sobre o botão de downloads e pressione `Ctrl+S`. A barra deve mudar de estado imediatamente e a janela deve continuar respondendo.
- Com três abas abertas, volte à primeira e use `Shift+clique` em um link. Transforme a prévia em aba e feche-a com `Ctrl+W`. Confira o foco na primeira página. Faça o mesmo com um resultado da Memória.
- Reduza a janela a 626 × 420. Confira o menu e o botão de fechar em `Ctrl+,`, a busca e os filtros em `Ctrl+Shift+F`.

## Testes reproduzíveis

Na raiz do repositório, execute os testes com o binário de uma compilação local. O teste do bloqueador usa as listas na pasta `bloqueador/` ao lado do executável.

```sh
python3 tools/testar_movimento.py
python3 tools/testar_movimento.py --wayland
python3 tools/testar_bloqueador.py
```

Os testes abrem perfis temporários e páginas locais. A verificação do Wayland usa Sway no Xvfb com renderização por software. Essas capturas permitem conferir o deslocamento da interface. A taxa de quadros em um monitor físico depende de uma medição no equipamento.
