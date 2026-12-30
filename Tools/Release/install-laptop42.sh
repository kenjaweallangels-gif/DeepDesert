#!/bin/bash
# Copy this script alongside a verified game archive and a matching main bundle.
set -euo pipefail
cd "$(dirname "$0")"
if [[ $(uname -s)-$(uname -m) != Linux-x86_64 ]];then
 echo "Ожидается Linux x86-64." >&2;exit 1
fi
root=${DD_DEST:-"$HOME/DeepDesert-Laptop"}
mode=${1:-all}
case "$mode" in all|game|work) ;; *) echo 'bash Install.sh [all|game|work]' >&2;exit 2;; esac
if [[ -e "$root" || -L "$root" || "$root" != /* ]]; then
 echo "Нужен новый каталог с абсолютным путём. Выберите его через DD_DEST. Указано $root" >&2; exit 1
fi
verify(){
 local file=$1 digest
 test -f "$file" && test -f "$file.sha256" || { echo "Не хватает $file или его контрольной суммы." >&2; exit 1; }
 read -r digest _ < "$file.sha256"
 [[ $digest =~ ^[0-9a-f]{64}$ ]]
 printf '%s  %s\n' "$digest" "$file" | sha256sum --check
}
if [[ $mode != work ]];then
 shopt -s nullglob
 files=(DeepDesert-Linux-*.tar.gz)
 if [[ ${#files[@]} != 1 ]];then echo "В папке нужен один архив игры DeepDesert-Linux-*.tar.gz." >&2; exit 1;fi
 pkg=${files[0]}
 [[ $pkg =~ ^DeepDesert-Linux-v[0-9]+[a-z]*-[a-f0-9]+\.tar\.gz$ ]]
 verify "$pkg"
fi
if [[ $mode != game ]];then
 command -v git >/dev/null || { echo 'Для исходников нужен git. Только игра запускается через bash Install.sh game.' >&2; exit 1; }
 verify DeepDesert-main.bundle
fi
stage=$(mktemp -d -- "$root.tmp.XXXXXX")
trap 'rm -rf -- "$stage"' EXIT
if [[ $mode != work ]];then
 tar --no-same-owner -xzf "$pkg" -C "$stage" -- "${pkg%.tar.gz}"
 mv "$stage/${pkg%.tar.gz}" "$stage/Game"
 bash "$stage/Game/Play.sh" --check
fi
if [[ $mode != game ]];then
 src="$stage/DeepDesert"
 git clone -q --branch main -- DeepDesert-main.bundle "$src"
 git -C "$src" remote set-url origin https://github.com/kenjaweallangels-gif/DeepDesert.git
 git -C "$src" switch -qc laptop-january
 git -C "$src" fsck --connectivity-only
 if [[ $mode == all && $(git -C "$src" rev-parse HEAD) != "$(cat "$stage/Game/REVISION")" ]];then
  echo "Архив и история относятся к разным версиям. Проверьте комплект." >&2;exit 1
 fi
 bash "$src/Tools/Release/prepare.sh"
fi
mv -Tn -- "$stage" "$root"
test ! -e "$stage"
trap - EXIT
if [[ $mode != work ]];then printf 'Для запуска выполните\nbash %q\n' "$root/Game/Play.sh";fi
if [[ $mode != game ]];then printf 'Проект для разработки в ветке laptop-january\n%s\n' "$root/DeepDesert";fi
