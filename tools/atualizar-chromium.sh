#!/bin/bash
# Atualiza a base do Chromium. Tem que virar rotina: cada versão estável traz
# correções de segurança que só chegam a quem usa o Norte quando sai uma versão
# nova dele. A issue "Chromium novo" do repositório avisa quando isso acontece.
#
#   python3 -I tools/conferir_chromium.py <versão> --diff   ensaio com uma tag local
#   tools/atualizar-chromium.sh <versão>     prepara a árvore e reaplica os patches
#   (resolver os conflitos que ele listar)
#   tools/atualizar-chromium.sh --continuar  regenera os patches e mostra o que conferir
#
# Depois: tools/compilar.sh, testar um perfil antigo (cópia!) com a versão nova e
# empacotar. Mudar de versão principal recompila tudo: horas, em prioridade ociosa.
#
# NUNCA abrir um perfil de verdade antes do "comparar" do fim: a lista de experimentos
# muda a cada versão e já mudou o formato dos dados dos perfis (ver "Experimentos de
# teste do Chromium" no docs/ARQUITETURA.md).
set -euo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
SRC="${NAVEGADOR_SRC:-$HOME/Work/navegador-chromium/src}"
BACKUP="$HOME/.local/share/navegador/backup"
export PATH="$HOME/.local/share/navegador/depot_tools:$PATH"
PRIO=(nice -n 19 ionice -c3)

if [[ "${1:-}" = --continuar ]]; then
  ANTIGA=$(cat "$SRC/.versao-anterior-do-norte" 2>/dev/null || true)
  git -C "$SRC" reset -q
  python3 -I "$RAIZ/tools/marca.py" --src "$SRC"
  "$RAIZ/tools/icones.sh"
  "$RAIZ/tools/fonte.sh" --gerar >/dev/null
  git -C "$RAIZ" status --short patches CHROMIUM_VERSION | head -40
  if [[ -n "$ANTIGA" ]]; then
    echo; echo "=== Experimentos: o que mudou desde a $ANTIGA (olhe os [ARMAZENAMENTO])"
    python3 -I "$RAIZ/tools/lista_de_teste.py" comparar "$BACKUP/antes-de-$ANTIGA/fieldtrial.json" |
      grep -E 'ARMAZENAMENTO|^~' | cut -c1-170 || true
  fi
  echo; echo "=== Recursos de IA ligados que o kSemIA não cobre (acrescentar em sem_ia.cc)"
  python3 -I "$RAIZ/tools/lista_de_teste.py" ia | cut -c1-170
  exit 0
fi

NOVA="${1:?uso: tools/atualizar-chromium.sh <versão> | --continuar}"
ANTIGA=$(cat "$RAIZ/CHROMIUM_VERSION")
[[ "$NOVA" != "$ANTIGA" ]] || { echo "Já está na $NOVA." >&2; exit 1; }
if [[ -n "$(git -C "$RAIZ" status --porcelain -- patches navegador)" ]]; then
  echo "Há mudanças sem commit em patches/ ou navegador/: resolva antes." >&2
  exit 1
fi

# A árvore tem que bater com os patches, senão o trabalho sem commit se perde.
"$RAIZ/tools/fonte.sh" --gerar >/dev/null
if [[ -n "$(git -C "$RAIZ" status --porcelain -- patches)" ]]; then
  echo "A árvore tem mudanças que não estão em patches/: confira e faça o commit." >&2
  exit 1
fi

GUARDAR="$BACKUP/antes-de-$ANTIGA"
mkdir -p "$GUARDAR"
cp "$SRC/testing/variations/fieldtrial_testing_config.json" "$GUARDAR/fieldtrial.json"
git -C "$SRC" diff --binary > "$GUARDAR/arvore.diff"
cp "$(dirname "$SRC")/.gclient" "$GUARDAR/gclient"
echo "$ANTIGA" > "$SRC/.versao-anterior-do-norte"

cd "$SRC"
git stash push -q -m "norte em cima do $ANTIGA"
"${PRIO[@]}" git fetch -q --depth 1 origin "refs/tags/$NOVA:refs/tags/$NOVA"
# Dependência que vinha do DEPS (com git próprio) e passou a fazer parte do src
# barra o checkout com "untracked working tree files would be overwritten" (no
# 158, a third_party/libsync/src): a pasta dela vai pro backup.
if ! saida=$("${PRIO[@]}" git checkout -q --detach "$NOVA" 2>&1); then
  mapfile -t presos < <(sed -n 's/^\t//p' <<<"$saida")
  [[ ${#presos[@]} -gt 0 ]] || { echo "$saida" >&2; exit 1; }
  # Primeiro acha todas as pastas (com o .git ainda no lugar), depois move.
  declare -A pastas=()
  for arquivo in "${presos[@]}"; do
    dir=$(dirname "$arquivo")
    while [[ "$dir" != . && ! -e "$dir/.git" ]]; do dir=$(dirname "$dir"); done
    [[ "$dir" != . ]] || { echo "$saida" >&2; exit 1; }
    pastas["$dir"]=1
  done
  mkdir -p "$GUARDAR/deps"
  for dir in "${!pastas[@]}"; do
    mv "$dir" "$GUARDAR/deps/${dir//\//_}"
    echo "Agora faz parte do src, foi pro backup: $dir"
  done
  "${PRIO[@]}" git checkout -q --detach "$NOVA"
fi
cd ..
sed -i "s#refs/tags/$ANTIGA#refs/tags/$NOVA#" .gclient
"${PRIO[@]}" gclient sync --no-history --shallow --nohooks -j 8 --force
"${PRIO[@]}" gclient runhooks

# Perfil de uso das funções prontas do V8: o v8_enable_builtins_optimization (nos
# args) as ordena e otimiza com ele. É um arquivo por versão exata do V8, que o
# próprio time do V8 publica; o hook que baixa isso só roda com o PGO do Google
# ligado no .gclient. O de outra versão não serve (o --check-v8-revision confere, e
# a compilação para logo no começo, no mksnapshot).
if ! "${PRIO[@]}" python3 "$SRC/v8/tools/builtins-pgo/download_profiles.py" download \
     --depot-tools "$HOME/.local/share/navegador/depot_tools" --check-v8-revision; then
  cat >&2 <<FIM
AVISO: não baixou o perfil do V8 da $NOVA. Tente de novo antes de compilar:
  python3 $SRC/v8/tools/builtins-pgo/download_profiles.py download \\
    --depot-tools ~/.local/share/navegador/depot_tools --check-v8-revision
Se essa versão não tem perfil publicado, tire o v8_enable_builtins_optimization de
tools/args-release.gn e tools/args-win.gn (se estiver lá) até a próxima.
FIM
fi
echo "$NOVA" > "$RAIZ/CHROMIUM_VERSION"

python3 -I "$RAIZ/tools/reaplicar.py" "$RAIZ" "$SRC"
cat <<FIM

Agora: resolva os conflitos listados (procure <<<<<<< ours, que é a $NOVA, e
>>>>>>> theirs, que é o Norte em cima da $ANTIGA) e rode:

  tools/atualizar-chromium.sh --continuar
FIM
