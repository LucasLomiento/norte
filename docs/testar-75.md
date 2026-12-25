# Conferir o Norte 158.0.8127.107-75 no Linux

## Barra de endereço

As capturas usam a mesma página HTTPS instalável, servida localmente. Na versão 74, a opção “Sempre mostrar URLs completos” estava ligada. Na 75, estava desligada. A última linha mostra uma página HTTP.

![Na 74, o primeiro clique desloca o texto e o segundo repõe os prefixos. Na 75, o texto fica alinhado e o botão de controles permanece à direita. Em HTTP, o aviso continua visível.](imagens/barra-75.png)

## O que conferir

1. Abra `https://www.example.com/watch?v=norte` no ambiente de teste. Passe o mouse na barra, clique duas vezes com uma pausa entre os cliques e use `Ctrl+L`. O campo deve manter `example.com/watch?v=norte`. O segundo clique posiciona o cursor.
2. Dê um clique duplo rápido em `watch` e copie. Só a palavra selecionada deve ir para a área de transferência. Use `Ctrl+L` e `Ctrl+C` ou, com a página em foco, `Ctrl+Shift+C`. Os dois atalhos de cópia devem preservar o endereço completo.
3. Altere só o parâmetro, troque de aba, volte e pressione Enter. A requisição deve ir para `www.example.com`. Se colar `example.com/substituido` sobre tudo, o destino deve ser `example.com`.
4. Confira o painel logo abaixo dos controles à direita. Numa página instalável, abra `Alt+F` e entre em **Transmitir, salvar e compartilhar**. A opção de instalar deve aparecer nesse menu e ficar fora da barra.
5. Confira `http://example.com/aberto` com o aviso “Não seguro”. Em HTTPS, confira também um subdomínio como `blog.`, uma porta como `:8443` e um fragmento.
6. O certificado de teste não cobre `nome-invalido.example.org`. A barra deve exibir o alerta em vermelho e o endereço completo, com `https://` riscado. O teste termina na página de erro.

## Testes reproduzíveis

Na raiz do repositório, rode os dois modos com o binário compilado ou instalado. Sem um caminho explícito, o script procura `out/release/chrome` na árvore do Chromium.

```sh
python3 tools/testar_endereco.py /usr/lib/norte/norte --saida out/barra-normal
python3 tools/testar_endereco.py /usr/lib/norte/norte --completo --saida out/barra-completa
```

O modo `--completo` ativa “Sempre mostrar URLs completos” no perfil de teste. Nesse modo, o texto deve manter o protocolo e o `www.` ao longo dos cliques.

O teste usa Xvfb, xauth, libXtst, dbus-run-session, Pillow com XCB, PyGObject com GTK 3, OpenSSL e `certutil` do NSS. A janela roda em uma tela virtual, com perfil e área de transferência próprios. O Chromium resolve os domínios de teste para dois servidores em `127.0.0.1`. A confiança no certificado local fica restrita ao diretório temporário, removido ao final do teste.
