// O lado da página do "Apagar elementos deste site" (apagador.h): a camada
// que acompanha o ponteiro, realça o pedaço apontado e escreve o seletor dele.
//
// Roda no mundo isolado do Norte, dentro de uma raiz fechada: os scripts da
// página não alcançam nem as funções nem os botões daqui. O script só mostra
// e escolhe; quem guarda é o C++, que lê o que foi apagado pelo ler() e
// confere cada seletor (estilos::SeletorValido).
//
// É uma função de `config`: {fundo, texto, acento, sobre: cores em CSS;
// salvar: boolean}.
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_APAGADOR_JS_H_
#define NAVEGADOR_BROWSER_UI_APAGADOR_JS_H_

namespace navegador::apagador {

inline constexpr char16_t kJsDoApagador[] = uR"js((config => {
  'use strict';
  const raiz = document.documentElement;
  if (!(raiz instanceof HTMLHtmlElement) || !document.body) {
    return {aberto: false, seletores: []};
  }

  const parado = matchMedia('(prefers-reduced-motion: reduce)').matches;
  const SUMICO = 160;
  const TAMANHO_DO_SELETOR = 512;
  const IGUAIS = 60;

  // --- Seletores -------------------------------------------------------------

  // Classes de aparência (Tailwind, Bootstrap) e de estado: não dizem o que o
  // elemento é e mudam sozinhas.
  const APARENCIA = new RegExp(
      '^-?(m|p)[trblxyse]?-|^-?(w|h|min|max|size|gap|grid|flex|col|row|text|' +
      'bg|border|rounded|shadow|font|leading|tracking|items|justify|content|' +
      'self|place|order|z|top|left|right|bottom|inset|opacity|overflow|' +
      'cursor|transition|duration|ease|delay|space|divide|ring|object|aspect|' +
      'float|align|position|d|g|gx|gy|translate|scale|rotate|transform|' +
      'whitespace|break|line|select|pointer|fill|stroke|basis|grow|shrink)-');
  const ESTADO = new RegExp(
      '^(is|has|js|no|ng|v|was|did)-|^(active|hover|focus|focused|selected|' +
      'open|opened|close|closed|show|shown|visible|invisible|hidden|hide|' +
      'loaded|loading|lazy|lazyload|lazyloaded|animated|fade|in|out|' +
      'collapse|collapsed|expanded|current|disabled|enabled|sticky|fixed|' +
      'absolute|relative|static|block|inline|inline-block|inline-flex|flex|' +
      'grid|table|contents|container|row|col|first|last|odd|even|clearfix|' +
      'truncate|uppercase|lowercase|capitalize|italic|underline|grow|shrink|' +
      'isolate|group|peer|transition|transform|filter|border|rounded|shadow|' +
      'ring|antialiased|sr-only|dark|light)$', 'i');

  // Nome tirado de um sorteio do compilador do site (css-1x2y3z, x9f619):
  // muda a cada versão dele.
  const sorteado = pedaco =>
      (/\d/.test(pedaco) && /[a-z]/i.test(pedaco) &&
       !/^[a-z]{2,}\d{1,2}$/i.test(pedaco)) ||
      /^\d{4,}$/.test(pedaco) ||
      (pedaco.length >= 5 && !/[aeiouy]/i.test(pedaco)) ||
      (pedaco.length <= 9 && /[a-z][A-Z]+[a-z]*[A-Z]/.test(pedaco));

  const legivel = nome =>
      nome.length >= 2 && nome.length <= 60 && /^-?[a-z_]/i.test(nome) &&
      !/[^\w\u00a0-\uffff-]/.test(nome) &&
      /[a-z]{2}/i.test(nome) &&
      !nome.split(/[-_]+/).filter(Boolean).some(sorteado);

  const classesDe = el => {
    const seletores = [];
    for (const classe of el.classList) {
      if (APARENCIA.test(classe) || ESTADO.test(classe)) {
        continue;
      }
      if (legivel(classe)) {
        seletores.push('.' + CSS.escape(classe));
        continue;
      }
      // Módulo de CSS (Card_root__3xYz1): o começo é o nome escrito no
      // código do site.
      const modulo = /^([A-Za-z][\w-]*?[a-z]__?)[\w-]{4,8}$/.exec(classe);
      if (modulo && modulo[1].length >= 6 &&
          legivel(modulo[1].replace(/_+$/, ''))) {
        seletores.push(`[class*="${modulo[1]}"]`);
      }
    }
    return seletores;
  };

  const texto = valor => '"' + valor.replace(/["\\]/g, '\\$&') + '"';

  const cabe = seletor =>
      !/[{}<\u0000-\u001f\u007f]|\/\*/.test(seletor) &&
      new TextEncoder().encode(seletor).length <= TAMANHO_DO_SELETOR;

  // Os elementos que o seletor pega, ou null se ele não serve pra `el`: não
  // pega ele, ou pega junto algo que não dá pra apagar.
  const conferir = (seletor, el) => {
    if (!cabe(seletor)) {
      return null;
    }
    let pegos;
    try {
      pegos = [...document.querySelectorAll(seletor)];
    } catch {
      return null;
    }
    const serve = pegos.includes(el) &&
        pegos.every(p => p === el || (!p.contains(el) && !p.contains(host) &&
                                      p !== raiz && p !== document.body));
    return serve ? pegos : null;
  };

  // Os seletores que dizem o que o elemento é, do mais firme pro menos.
  function* proprios(el) {
    const tag = CSS.escape(el.localName);
    if (el.id) {
      if (legivel(el.id)) {
        yield '#' + CSS.escape(el.id);
      } else {
        // "div-gpt-ad-1714": o número muda a cada carga, o começo não.
        const comeco = /^([a-z][a-z_-]{5,}?)[-_]?\d/i.exec(el.id);
        if (comeco) {
          yield `${tag}[id^=${texto(comeco[1])}]`;
        }
      }
    }
    for (const nome of ['data-testid', 'data-test-id', 'data-test', 'data-qa',
                        'data-cy', 'data-component', 'data-ad-slot']) {
      const valor = el.getAttribute(nome);
      if (valor && valor.length <= 80 && !/\d{4,}/.test(valor)) {
        yield `${tag}[${nome}=${texto(valor)}]`;
      }
    }
  }

  // As classes, das mais raras pras mais comuns, juntas até pegar o menor
  // grupo possível.
  const porClasses = el => {
    const tag = CSS.escape(el.localName);
    const classes =
        classesDe(el)
            .map(c => ({c, n: document.querySelectorAll(c).length}))
            .sort((a, b) => a.n - b.n);
    let melhor = null;
    let seletor = tag;
    for (const {c} of classes.slice(0, 4)) {
      seletor += c;
      const pegos = conferir(seletor, el);
      if (pegos && (!melhor || pegos.length < melhor.pegos.length)) {
        melhor = {seletor, pegos};
      }
      if (melhor?.pegos.length === 1) {
        break;
      }
    }
    return melhor;
  };

  // O que muda com o conteúdo: só quando não há nome melhor.
  function* peloConteudo(el) {
    const tag = CSS.escape(el.localName);
    for (const nome of ['aria-label', 'name', 'title', 'alt']) {
      const valor = el.getAttribute(nome)?.trim();
      if (valor && valor.length <= 80 && !/\d{4,}/.test(valor)) {
        yield `${tag}[${nome}=${texto(el.getAttribute(nome))}]`;
      }
    }
  }

  const soEle = (seletor, el) => {
    const pegos = conferir(seletor, el);
    return pegos?.length === 1 ? {seletor, pegos} : null;
  };

  // Um nome só dele, curto, pra ancorar o caminho dos que estão dentro.
  const ancora = el => {
    for (const seletor of proprios(el)) {
      if (soEle(seletor, el)) {
        return seletor;
      }
    }
    const classes = porClasses(el);
    return classes?.pegos.length === 1 ? classes.seletor : null;
  };

  const passo = el => {
    const tag = CSS.escape(el.localName);
    const irmaos = [...(el.parentElement?.children ?? [])].filter(
        i => i.localName === el.localName);
    return irmaos.length > 1 ?
        `${tag}:nth-of-type(${irmaos.indexOf(el) + 1})` : tag;
  };

  // A posição muda de uma página pra outra do site, e a lista vale pra todas:
  // o seletor não pega quem guarda o conteúdo principal (ou um formulário, o
  // de entrar na conta), se o apagado não guardava.
  const freio = el => {
    const sem = ['h1', 'h2', 'main', 'article', '[role=main]', 'form',
                 'textarea', 'input[type=password]', 'video'].filter(
        s => !el.matches(s) && !el.querySelector(s)).join(',');
    return sem && `:not(${sem}):not(:has(${sem}))`;
  };

  const peloCaminho = el => {
    let caminho = passo(el) + freio(el);
    for (let pai = el.parentElement; pai; pai = pai.parentElement) {
      if (pai === document.body) {
        return soEle('body > ' + caminho, el);
      }
      const nome = ancora(pai);
      const achado = nome && soEle(`${nome} > ${caminho}`, el);
      if (achado) {
        return achado;
      }
      caminho = `${passo(pai)} > ${caminho}`;
      if (!cabe(caminho)) {
        return null;
      }
    }
    return null;
  };

  const area = el => {
    const r = el.getBoundingClientRect();
    return r.width * r.height;
  };

  // Um grupo de iguais sai junto quando é mesmo um punhado de peças: uma
  // classe do texto corrido levaria a página toda.
  const grupoServe = pegos =>
      pegos.length <= IGUAIS &&
      pegos.every(p => !recusa(p)) &&
      pegos.reduce((soma, p) => soma + visivel(p), 0) <=
          .7 * innerWidth * innerHeight;

  const achar = (el, sozinho) => {
    for (const seletor of proprios(el)) {
      const pegos = conferir(seletor, el);
      if (pegos && (pegos.length === 1 || (!sozinho && grupoServe(pegos)))) {
        return {seletor, pegos};
      }
    }
    const classes = porClasses(el);
    if (classes && (classes.pegos.length === 1 ||
                    (!sozinho && grupoServe(classes.pegos)))) {
      return classes;
    }
    // Só dentro do pedaço da página em que ele está.
    if (classes && !sozinho) {
      for (let pai = el.parentElement; pai && pai !== document.body;
           pai = pai.parentElement) {
        const nome = ancora(pai);
        if (nome) {
          const seletor = `${nome} ${classes.seletor}`;
          const pegos = conferir(seletor, el);
          if (pegos && grupoServe(pegos)) {
            return {seletor, pegos};
          }
          break;
        }
      }
    }
    for (const seletor of peloConteudo(el)) {
      const achado = soEle(seletor, el);
      if (achado) {
        return achado;
      }
    }
    return peloCaminho(el);
  };

  // --- O que pode sair -------------------------------------------------------

  // A área dele que está na tela.
  const visivel = el => {
    const r = el.getBoundingClientRect();
    return Math.max(0, Math.min(r.right, innerWidth) - Math.max(r.left, 0)) *
        Math.max(0, Math.min(r.bottom, innerHeight) - Math.max(r.top, 0));
  };

  const parteDaPagina = el => {
    const todos = document.body.getElementsByTagName('*').length;
    return todos > 30 ? el.getElementsByTagName('*').length / todos : 0;
  };

  // Tem página embaixo dele? Um aplicativo inteiro numa caixa fixa não tem.
  const PONTOS = [.1, .3, .5, .7, .9];
  const temPaginaEmbaixo = el => PONTOS.some(x => PONTOS.some(
      y => document.elementsFromPoint(x * innerWidth, y * innerHeight)
               .some(q => q !== host && q !== raiz && q !== document.body &&
                          !el.contains(q) && !q.contains(el))));

  // Por que não dá pra apagar (vazio: dá).
  const recusa = el => {
    if (el === raiz || el === document.body) {
      return 'A página inteira não sai';
    }
    // Escondido, um diálogo aberto assim continua travando o resto da página.
    if (el.matches('dialog:modal') || el.querySelector('dialog:modal')) {
      return 'Esta janela trava a página: feche pelo botão dela';
    }
    if (parteDaPagina(el) > .85) {
      return 'Aqui dentro está quase toda a página';
    }
    // Uma cortina por cima da página (aviso, assinatura) cobre a tela e pode
    // sair; a página em si, não.
    if (visivel(el) >= .85 * innerWidth * innerHeight &&
        !(['fixed', 'absolute'].includes(getComputedStyle(el).position) &&
          parteDaPagina(el) < .2 && temPaginaEmbaixo(el))) {
      return 'Grande demais pra apagar';
    }
    return '';
  };

  const NOMES = {
    img: 'Imagem', picture: 'Imagem', svg: 'Imagem', canvas: 'Imagem',
    figure: 'Imagem', video: 'Vídeo', audio: 'Áudio', iframe: 'Quadro',
    embed: 'Quadro', object: 'Quadro', a: 'Link', button: 'Botão',
    ul: 'Lista', ol: 'Lista', li: 'Item', nav: 'Menu', table: 'Tabela',
    form: 'Formulário', header: 'Topo', footer: 'Rodapé', aside: 'Coluna',
    p: 'Texto', h1: 'Título', h2: 'Título', h3: 'Título', h4: 'Título',
    h5: 'Título', h6: 'Título', span: 'Texto', input: 'Campo',
    textarea: 'Campo', select: 'Campo',
  };
  const nomeDe = el =>
      el.getAttribute('role') === 'button' ||
              el.matches('input[type=button], input[type=submit]') ?
      'Botão' :
      NOMES[el.localName] ?? 'Bloco';

  // Do elemento apontado pra fora, um por tamanho: a caixa que só embrulha
  // outra sai junto com ela, senão ficaria um vazio no lugar.
  const niveisDe = el => {
    el = el.closest('svg') ?? el;
    for (let svg = el; (svg = svg.parentElement?.closest('svg'));) {
      el = svg;
    }
    const niveis = [];
    for (; el && el !== document.body && el !== raiz; el = el.parentElement) {
      const r = el.getBoundingClientRect();
      const ultimo = niveis.at(-1);
      if (ultimo && Math.abs(ultimo.w - r.width) <= 8 &&
          Math.abs(ultimo.h - r.height) <= 8) {
        if (!recusa(el)) {
          ultimo.el = el;
        }
      } else if (r.width && r.height) {
        niveis.push({el, w: r.width, h: r.height});
      }
    }
    return niveis.map(n => n.el);
  };

  // --- A camada --------------------------------------------------------------

  const host = document.createElement('norte-apagador');
  const sombra = host.attachShadow({mode: 'closed'});
  // Inline e com !important: ganha de qualquer folha da página.
  for (const [nome, valor] of Object.entries({
         all: 'initial', display: 'block', position: 'fixed', inset: '0',
         'z-index': '2147483647', 'pointer-events': 'auto',
       })) {
    host.style.setProperty(nome, valor, 'important');
  }
  host.setAttribute('popover', 'manual');

  const visual = new CSSStyleSheet();
  visual.replaceSync(`
    * { box-sizing: border-box; }
    :host { --fundo: ${config.fundo}; --texto: ${config.texto};
            --acento: ${config.acento}; --sobre: ${config.sobre}; }
    .camada, .realces, .pilula, .rotulo {
      font: 500 13px/18px Geist, system-ui, sans-serif;
      letter-spacing: 0;
    }
    .camada { cursor: crosshair; inset: 0; outline: none; position: absolute;
              touch-action: pan-x pan-y; }
    .realces { inset: 0; overflow: hidden; pointer-events: none;
               position: absolute; }
    .realce { border-radius: 8px; left: 0; position: absolute; top: 0; }
    .igual { background: color-mix(in srgb, var(--acento) 9%, transparent);
             box-shadow: inset 0 0 0 1px
                 color-mix(in srgb, var(--acento) 55%, transparent); }
    .alvo { background: color-mix(in srgb, var(--acento) 18%, transparent);
            box-shadow: inset 0 0 0 2px var(--acento);
            opacity: 0; transition: opacity 120ms; }
    .alvo.desliza { transition: opacity 120ms, width 120ms ease-out,
                    height 120ms ease-out, transform 120ms ease-out; }
    .alvo.fora { background: rgb(128 128 128 / .14);
                 box-shadow: inset 0 0 0 2px rgb(128 128 128 / .7); }
    .rotulo { background: var(--acento); border-radius: 6px;
              color: var(--sobre); font-size: 12px; left: 0;
              max-width: calc(100vw - 16px); opacity: 0; overflow: hidden;
              padding: 3px 8px; pointer-events: none; position: absolute;
              text-overflow: ellipsis; top: 0; transition: opacity 120ms;
              white-space: nowrap; }
    .rotulo.fora { background: var(--fundo); color: var(--texto); }
    .visivel { opacity: 1; }
    .pilula { align-items: center; background: var(--fundo);
              border-radius: 24px; bottom: 24px;
              box-shadow: 0 0 0 1px rgb(255 255 255 / .08),
                          0 8px 28px rgb(0 0 0 / .32);
              color: var(--texto); display: flex; gap: 14px; height: 48px;
              left: 50%; max-width: calc(100vw - 24px);
              padding: 0 8px 0 20px; pointer-events: none; position: absolute;
              transform: translateX(-50%); white-space: nowrap; }
    .recado { overflow: hidden; text-overflow: ellipsis; }
    .dica { align-items: center; display: flex; gap: 4px; opacity: .66; }
    .dica span { margin-left: 2px; }
    kbd { background: rgb(255 255 255 / .12); border-radius: 5px;
          font: inherit; font-size: 11px; line-height: 18px; min-width: 20px;
          padding: 0 5px; text-align: center; }
    .botoes { display: flex; gap: 6px; pointer-events: auto; }
    button { appearance: none; background: rgb(255 255 255 / .12); border: 0;
             border-radius: 16px; color: inherit; cursor: default;
             font: inherit; height: 32px; margin: 0; outline: none;
             padding: 0 14px; transition: background 120ms, opacity 120ms; }
    button:hover { background: rgb(255 255 255 / .2); }
    button:active { background: rgb(255 255 255 / .26); }
    button:focus-visible { box-shadow: 0 0 0 2px var(--acento); }
    button:disabled { opacity: .4; pointer-events: none; }
    .pronto { background: var(--acento); color: var(--sobre); }
    .pronto:hover, .pronto:active {
      background: color-mix(in srgb, var(--acento) 86%, white); }
    .pronto:focus-visible { box-shadow: 0 0 0 2px var(--fundo),
                                        0 0 0 4px var(--acento); }
    .voz { clip-path: inset(50%); height: 1px; overflow: hidden;
           position: absolute; width: 1px; }
    @media (max-width: 640px) { .dica { display: none; } }
    @media (prefers-reduced-motion: reduce) { * { transition: none !important; } }
  `);
  sombra.adoptedStyleSheets = [visual];

  const novo = (tag, classe, conteudo) => {
    const el = document.createElement(tag);
    el.className = classe;
    if (conteudo) {
      el.textContent = conteudo;
    }
    return el;
  };
  const camada = novo('div', 'camada');
  camada.tabIndex = -1;
  const realces = novo('div', 'realces');
  const iguais = novo('div', '');
  const alvo = novo('div', 'realce alvo');
  const rotulo = novo('div', 'rotulo');
  realces.append(iguais, alvo, rotulo);

  const pilula = novo('div', 'pilula');
  pilula.setAttribute('role', 'toolbar');
  pilula.setAttribute('aria-label', 'Apagar elementos deste site');
  const recado = novo('div', 'recado');
  const dica = novo('div', 'dica');
  dica.append(novo('kbd', '', '↑'), novo('kbd', '', '↓'),
              novo('span', '', 'aumenta ou diminui'));
  const botoes = novo('div', 'botoes');
  const desfazerBotao = novo('button', '', 'Desfazer');
  desfazerBotao.title = 'Ctrl+Z';
  const pronto = novo('button', 'pronto', 'Pronto');
  pronto.title = 'Esc';
  botoes.append(desfazerBotao, pronto);
  pilula.append(recado, dica, botoes);
  const voz = novo('div', 'voz');
  voz.setAttribute('role', 'status');
  sombra.append(camada, realces, pilula, voz);

  // --- Estado ----------------------------------------------------------------

  let aberto = true;
  // Os apagados nesta vez, do primeiro pro último: {seletor, forte, embutidos,
  // rolagem}. `forte`, `embutidos` e `rolagem`: ver apagar().
  const apagados = [];
  const folha = new CSSStyleSheet();
  // O que está apontado: {niveis, nivel, el, seletor, pegos, recusa}.
  let mira = null;
  let ponteiro = null;
  let sozinho = false;
  let quadro = 0;
  let ocupado = false;
  // O que está sumindo agora, e como acabar já com a animação dele.
  let pendente = null;
  let terminar = null;
  let ancoragens = 0;
  const focoDeAntes = document.activeElement;

  const pintarFolha = () => {
    folha.replaceSync(
        apagados.map(a => `${a.forte ?? a.seletor}{display:none !important}` +
                          (a.rolagem ? REGRA_DA_ROLAGEM[a.rolagem] : ''))
            .join('\n'));
    // A página pode ter trocado a lista inteira de folhas.
    if (!document.adoptedStyleSheets.includes(folha)) {
      document.adoptedStyleSheets = [...document.adoptedStyleSheets, folha];
    }
  };

  let avisoAte = 0;
  const atualizarPilula = aviso => {
    clearTimeout(avisoAte);
    if (aviso) {
      avisoAte = setTimeout(atualizarPilula, 4000);
    }
    const n = apagados.length;
    recado.textContent = aviso ||
        (n === 0 ?
             `Clique no que quer tirar ${
                 config.salvar ? 'deste site' : 'desta página'}` :
             `${n === 1 ? '1 apagado' : n + ' apagados'}${
                 config.salvar ? ' neste site' :
                                 ', só até recarregar (janela anônima)'}`);
    desfazerBotao.disabled = n === 0;
  };

  const posicionar = desliza => {
    const visivelAgora = !!mira && mira.el.isConnected;
    alvo.classList.toggle('visivel', visivelAgora);
    rotulo.classList.toggle('visivel', visivelAgora);
    if (!visivelAgora) {
      iguais.replaceChildren();
      return;
    }
    const encaixar = (caixa, el) => {
      const r = el.getBoundingClientRect();
      caixa.style.transform = `translate(${r.left}px, ${r.top}px)`;
      caixa.style.width = r.width + 'px';
      caixa.style.height = r.height + 'px';
      return r;
    };
    alvo.classList.toggle('desliza', desliza);
    const r = encaixar(alvo, mira.el);
    const outros = mira.pegos.filter(p => p !== mira.el);
    while (iguais.childElementCount > outros.length) {
      iguais.lastElementChild.remove();
    }
    while (iguais.childElementCount < outros.length) {
      iguais.append(novo('div', 'realce igual'));
    }
    outros.forEach((el, i) => encaixar(iguais.children[i], el));
    // Em cima do realce; sem lugar ali, embaixo; e por dentro dele quando
    // ele toma a altura toda.
    const caixa = rotulo.getBoundingClientRect();
    const x = Math.min(Math.max(8, r.left), innerWidth - caixa.width - 8);
    const y = r.top >= caixa.height + 12 ? r.top - caixa.height - 4 :
        r.bottom + caixa.height + 12 <= innerHeight ? Math.max(8, r.bottom + 4) :
                                                      8;
    rotulo.style.transform = `translate(${Math.max(8, x)}px, ${y}px)`;
  };

  const mostrar = (niveis, nivel) => {
    const el = niveis?.[nivel];
    if (!el) {
      mira = null;
      posicionar(false);
      return;
    }
    const motivo = recusa(el);
    const achado = motivo ? null : achar(el, sozinho);
    const antes = mira;
    mira = {
      niveis, nivel, el,
      seletor: achado?.seletor ?? '',
      pegos: achado?.pegos ?? [el],
      recusa: motivo || (achado ? '' : 'Este não dá pra apagar'),
    };
    const mais = mira.pegos.length - 1;
    rotulo.textContent = mira.recusa ||
        nomeDe(el) +
            (mais ? ` e mais ${mais} ${mais === 1 ? 'igual' : 'iguais'}` +
                    ' (Shift: só este)' : '');
    alvo.classList.toggle('fora', !!mira.recusa);
    rotulo.classList.toggle('fora', !!mira.recusa);
    posicionar(!!antes && !parado);
  };

  const embaixo = (x, y) =>
      document.elementsFromPoint(x, y).find(el => el !== host);

  // Aponta o que está sob o ponteiro. Alargada pelas setas, a escolha vale
  // enquanto o ponteiro não sai dela.
  const mirar = () => {
    if (!ponteiro || ocupado || !aberto) {
      return;
    }
    if (mira?.nivel > 0 && mira.el.isConnected) {
      const r = mira.el.getBoundingClientRect();
      if (ponteiro.x >= r.left && ponteiro.x <= r.right &&
          ponteiro.y >= r.top && ponteiro.y <= r.bottom) {
        return;
      }
    }
    const el = embaixo(ponteiro.x, ponteiro.y);
    const niveis = el ? niveisDe(el) : [];
    if (niveis[0] !== mira?.niveis[0] || mira?.nivel > 0) {
      mostrar(niveis, 0);
    }
  };

  const mirarLogo = () => {
    quadro ||= requestAnimationFrame(() => {
      quadro = 0;
      mirar();
    });
  };

  const trocarNivel = para => {
    if (!mira || ocupado) {
      return;
    }
    const el = mira.niveis[mira.nivel + para];
    if (!el || (para > 0 && recusa(el))) {
      voz.textContent = para > 0 ? 'Não dá pra aumentar mais' :
                                   'Não dá pra diminuir mais';
      return;
    }
    mostrar(mira.niveis, mira.nivel + para);
    voz.textContent = rotulo.textContent;
  };

  // --- Apagar e desfazer -----------------------------------------------------

  const sumiu = el => !el.isConnected || getComputedStyle(el).display === 'none';

  // A mesma coisa que estilos::CssDosApagados põe na próxima carga.
  // Com força de id: a trava do site também pode ter !important.
  const SOLTA = ':is(html,body,#_#_#_){overflow-y:visible !important}';
  const REGRA_DA_ROLAGEM = {
    '!rolagem': SOLTA,
    '!rolagem-fixa':
        SOLTA + ':is(body,#_#_#_){position:static !important}',
  };

  // O aviso que cobre a página (cookies, assinatura) costuma travar a rolagem
  // dela também. Sem ele, a página ficava à vista e parada.
  const cobreAPagina = el => {
    const parte = visivel(el) / (innerWidth * innerHeight);
    // A caixa do aviso costuma estar num embrulho fixo que o ponteiro
    // atravessa.
    for (let p = el; p && p !== document.body; p = p.parentElement) {
      const posicao = getComputedStyle(p).position;
      if (posicao === 'fixed') {
        return parte >= .12;
      }
      if (posicao === 'absolute' && parte >= .85) {
        return true;
      }
    }
    return false;
  };
  const travaDaRolagem = () => {
    if (Math.max(raiz.scrollHeight, document.body.scrollHeight) <=
        innerHeight + 8) {
      return '';
    }
    const corpo = document.body;
    const daRaiz = getComputedStyle(raiz).overflowY;
    const {overflowY: doCorpo, position} = getComputedStyle(corpo);
    const passa = corpo.scrollHeight > corpo.clientHeight + 1;
    // Quem rola é o próprio body: nada preso.
    if (daRaiz !== 'visible' && passa && /auto|scroll/.test(doCorpo)) {
      return '';
    }
    // Um aplicativo que rola por dentro: o overflow escondido é dele, não do
    // aviso, e solto ele inteiro rolava pra fora da tela.
    if (document.elementsFromPoint(innerWidth / 2, innerHeight / 2)
            .some(e => e !== host && e !== raiz && e !== corpo &&
                      /auto|scroll/.test(getComputedStyle(e).overflowY) &&
                      e.scrollHeight > e.clientHeight + 1 &&
                      visivel(e) >= .4 * innerWidth * innerHeight)) {
      return '';
    }
    if (position === 'fixed') {
      return '!rolagem-fixa';
    }
    // O `overflow` do body só vale pra janela com o do html em `visible`.
    const presa = /hidden|clip/.test(daRaiz) ||
        /hidden|clip/.test(doCorpo) && (daRaiz === 'visible' || passa);
    return presa ? '!rolagem' : '';
  };

  // Um `display` com !important no próprio elemento ganha de qualquer folha
  // desta página. Na próxima carga não: lá a regra tem origem de usuário.
  const embutir = pegos => pegos.map(p => {
    const antes = [p, p.style.getPropertyValue('display'),
                   p.style.getPropertyPriority('display')];
    p.style.setProperty('display', 'none', 'important');
    return antes;
  });
  const desembutir = item => {
    for (const [p, valor, prioridade] of item?.embutidos ?? []) {
      p.style.setProperty('display', valor, prioridade);
    }
    for (const [p, nome, valor, prioridade] of item?.soltos ?? []) {
      p.style.setProperty(nome, valor, prioridade);
    }
  };

  const soltarRolagem = item => {
    item.rolagem = travaDaRolagem();
    if (!item.rolagem) {
      return;
    }
    const corpo = document.body;
    const fixa = item.rolagem === '!rolagem-fixa';
    // O body fixo guarda no `top` negativo onde a pessoa lia.
    const lia = fixa ? -parseFloat(getComputedStyle(corpo).top) : 0;
    pintarFolha();
    if (travaDaRolagem()) {
      // Trava com !important no próprio html ou body.
      item.soltos = [
        [raiz, 'overflow-y', 'visible'],
        [corpo, 'overflow-y', 'visible'],
        ...(fixa ? [[corpo, 'position', 'static']] : []),
      ].map(([p, nome, valor]) => {
        const antes = [p, nome, p.style.getPropertyValue(nome),
                       p.style.getPropertyPriority(nome)];
        p.style.setProperty(nome, valor, 'important');
        return antes;
      });
    }
    if (lia > 0) {
      scrollTo({top: lia, behavior: 'instant'});
    }
  };

  const apagar = () => {
    if (!mira || ocupado || !aberto) {
      return;
    }
    if (mira.recusa || !mira.el.isConnected) {
      voz.textContent = mira.recusa;
      return;
    }
    const {el, seletor, pegos} = mira;
    const nome = nomeDe(el);
    const item = {seletor};
    const cobria = pegos.some(cobreAPagina);
    ocupado = true;
    mira = null;
    posicionar(false);
    const animacoes = parado ? [] : pegos.map(
        p => p.animate([{}, {opacity: 0, scale: .97}],
                       {duration: SUMICO, easing: 'ease-in', fill: 'forwards'}));
    pendente = item;
    terminar = () => {
      terminar = null;
      pendente = null;
      clearTimeout(relogio);
      ocupado = false;
      apagados.push(item);
      pintarFolha();
      // A folha da página pode mostrar o elemento com mais força; um só id
      // que não existe, dentro do :is(), empresta a dele.
      if (!sumiu(el)) {
        const forte = `:is(${seletor},#_#_#_)`;
        if (conferir(forte, el)) {
          item.forte = forte;
          pintarFolha();
        }
      }
      if (!sumiu(el)) {
        item.embutidos = embutir(pegos.filter(p => p.style));
      }
      const deu = sumiu(el);
      if (!deu) {
        desembutir(apagados.pop());
        pintarFolha();
      } else if (cobria) {
        soltarRolagem(item);
        // O site pode travar só depois de o aviso sumir (ler).
        item.vigiarAte = performance.now() + 3000;
      }
      animacoes.forEach(a => a.cancel());
      atualizarPilula(deu ? '' : 'O site não deixa tirar este');
      voz.textContent = deu ? `${nome}: apagado` : recado.textContent;
      mirar();
    };
    const relogio = setTimeout(() => terminar?.(), parado ? 0 : SUMICO);
  };

  const desfazer = () => {
    if (ocupado || !apagados.length) {
      return;
    }
    desembutir(apagados.pop());
    pintarFolha();
    atualizarPilula();
    voz.textContent = 'Voltou';
    mira = null;
    mirar();
    posicionar(false);
  };

  // --- Entrar e sair ---------------------------------------------------------

  // No topo de tudo. Com um diálogo modal aberto, só o que está dentro dele
  // recebe o ponteiro.
  const ancorar = () => {
    const pai = [...document.querySelectorAll('dialog:modal')].at(-1) ?? raiz;
    if (host.parentNode === pai && host.matches(':popover-open')) {
      return;
    }
    // Uma página que tira a camada toda vez ganha: melhor sair do que brigar.
    if (++ancoragens > 20) {
      sair();
      return;
    }
    pai.append(host);
    host.showPopover();
    camada.focus({preventScroll: true});
  };

  const eventos = new AbortController();
  const ouvir = (quem, tipo, fazer, opcoes) => quem.addEventListener(
      tipo, e => e.isTrusted && fazer(e),
      {signal: eventos.signal, ...opcoes});

  const sair = agora => {
    if (!aberto) {
      return;
    }
    // Sair com um ainda sumindo: ele conta.
    terminar?.();
    aberto = false;
    eventos.abort();
    cancelAnimationFrame(quadro);
    const tirar = () => host.remove();
    if (agora || parado || !host.isConnected) {
      tirar();
    } else {
      // Já não segura o ponteiro enquanto some.
      host.style.setProperty('pointer-events', 'none', 'important');
      camada.style.pointerEvents = botoes.style.pointerEvents = 'none';
      for (const parte of [realces, pilula]) {
        parte.animate([{}, {opacity: 0}],
                      {duration: 140, easing: 'ease-in', fill: 'forwards'});
      }
      setTimeout(tirar, 140);
    }
    if (focoDeAntes instanceof HTMLElement && focoDeAntes.isConnected &&
        focoDeAntes !== document.body) {
      focoDeAntes.focus({preventScroll: true});
    }
  };

  // Quem rola sob o ponteiro: a camada está por cima e só deixaria rolar a
  // página toda.
  const rolavel = (el, dx, dy) => {
    for (; el && el !== document.body && el !== raiz; el = el.parentElement) {
      const estilo = getComputedStyle(el);
      const da = (eixo, passo, onde, tela, total) =>
          passo && /auto|scroll|overlay/.test(eixo) && total > tela &&
          (passo < 0 ? onde > 0 : onde + tela < total - 1);
      if (da(estilo.overflowY, dy, el.scrollTop, el.clientHeight,
             el.scrollHeight) ||
          da(estilo.overflowX, dx, el.scrollLeft, el.clientWidth,
             el.scrollWidth)) {
        return el;
      }
    }
    return null;
  };

  ouvir(camada, 'pointermove', e => {
    ponteiro = {x: e.clientX, y: e.clientY};
    if (sozinho !== e.shiftKey) {
      trocarSozinho(e.shiftKey);
    }
    mirarLogo();
  });
  ouvir(camada, 'pointerleave', () => {
    ponteiro = null;
    if (!mira?.nivel) {
      mira = null;
      posicionar(false);
    }
  });
  ouvir(camada, 'click', e => {
    ponteiro = {x: e.clientX, y: e.clientY};
    mirar();
    apagar();
  });
  ouvir(camada, 'contextmenu', e => e.preventDefault());
  ouvir(camada, 'wheel', e => {
    if (e.ctrlKey) {
      return;
    }
    const linha = e.deltaMode === 1 ? 40 : e.deltaMode === 2 ? innerHeight : 1;
    const el = rolavel(embaixo(e.clientX, e.clientY), e.deltaX, e.deltaY);
    if (el) {
      e.preventDefault();
      el.scrollBy({left: e.deltaX * linha, top: e.deltaY * linha,
                   behavior: 'instant'});
    }
  }, {passive: false});
  // Os cliques daqui não são da página (menus que fecham ao clicar fora).
  for (const tipo of ['pointerdown', 'pointerup', 'mousedown', 'mouseup',
                      'click', 'dblclick', 'auxclick', 'contextmenu']) {
    ouvir(sombra, tipo, e => e.stopPropagation());
  }
  // O foco fica na camada (ou num botão), que é quem as teclas esperam.
  ouvir(camada, 'mousedown', e => {
    e.preventDefault();
    camada.focus({preventScroll: true});
  });
  ouvir(desfazerBotao, 'click', desfazer);
  ouvir(pronto, 'click', () => sair());

  const trocarSozinho = valor => {
    sozinho = valor;
    if (mira && !ocupado) {
      mostrar(mira.niveis, mira.nivel);
    }
  };
  for (const tipo of ['keydown', 'keyup']) {
    ouvir(window, tipo, e => {
      if (e.key === 'Shift' && sozinho !== (tipo === 'keydown')) {
        trocarSozinho(tipo === 'keydown');
      }
    }, {capture: true});
  }
  ouvir(window, 'scroll', () => {
    posicionar(false);
    mirarLogo();
  }, {capture: true, passive: true});
  ouvir(window, 'resize', () => posicionar(false));
  // Guardada pelo voltar do navegador, a página voltaria com a camada e sem
  // ninguém pra atender as teclas.
  ouvir(window, 'pagehide', () => sair(true), {capture: true});

  const ler = () => {
    if (aberto) {
      ancorar();
      if (apagados.length && !document.adoptedStyleSheets.includes(folha)) {
        pintarFolha();
      }
      if (mira && !mira.el.isConnected) {
        // A página se redesenhou: aponta o que ficou no lugar.
        mira = null;
        mirar();
      }
      const preso = apagados.findLast(
          a => !a.rolagem && performance.now() < a.vigiarAte);
      if (preso && !ocupado) {
        soltarRolagem(preso);
      }
      posicionar(false);
    }
    // O que ainda está sumindo já vai: a página pode acabar antes da próxima
    // leitura. Se o site não deixar tirar, a seguinte vem sem ele.
    return {aberto, seletores: [...apagados, ...(pendente ? [pendente] : [])]
                                   .flatMap(a => a.rolagem ?
                                       [a.seletor, a.rolagem] : [a.seletor])};
  };

  // As teclas chegam pelo C++, antes da página (que podia engolir o Esc).
  const teclas = {
    sair: () => sair(),
    apagar: () => {
      const botao = sombra.activeElement;
      if (botao instanceof HTMLButtonElement) {
        // Um click() daqui não é de confiança pro ouvir().
        (botao === pronto ? sair : desfazer)();
      } else {
        apagar();
      }
    },
    alargar: () => trocarNivel(1),
    estreitar: () => trocarNivel(-1),
    desfazer,
  };

  globalThis.norteApagador = {
    ler,
    tecla: nome => {
      if (aberto) {
        teclas[nome]?.();
      }
      return ler();
    },
  };

  atualizarPilula();
  ancorar();
  if (!parado) {
    pilula.animate(
        [{opacity: 0, transform: 'translate(-50%, 8px)'}, {}],
        {duration: 180, easing: 'ease-out'});
  }
  return ler();
}))js";

}  // namespace navegador::apagador

#endif  // NAVEGADOR_BROWSER_UI_APAGADOR_JS_H_
