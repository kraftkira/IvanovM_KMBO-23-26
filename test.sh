#!/bin/bash
set -eu

program="./sed_simplified"
test_dir="$(mktemp -d)"
trap 'rm -rf "$test_dir"' EXIT

passed=0

check_file() {
    diff -u "$1" "$2"
    passed=$((passed + 1))
}

check_error() {
    file="$1"
    command="$2"
    before="$test_dir/before"
    cp "$file" "$before"

    if "$program" "$file" "$command" >/dev/null 2>&1; then
        echo "Ожидалась ошибка: $command" >&2
        exit 1
    fi

    cmp "$before" "$file"
    passed=$((passed + 1))
}

# Замена всех групп цифр.
printf 'id=12 x=3\n' > "$test_dir/input"
printf 'id=N x=N\n' > "$test_dir/expected"
"$program" "$test_dir/input" 's/[0-9]+/N/'
check_file "$test_dir/expected" "$test_dir/input"

# Удаление строк, которые начинаются с DEBUG.
printf 'DEBUG start\nINFO DEBUG mode\nINFO ready\n' > "$test_dir/input"
printf 'INFO DEBUG mode\nINFO ready\n' > "$test_dir/expected"
"$program" "$test_dir/input" '/^DEBUG/d'
check_file "$test_dir/expected" "$test_dir/input"

# Добавление текста в начало каждой строки, включая пустую.
printf 'one\n\ntwo\n' > "$test_dir/input"
printf '> one\n> \n> two\n' > "$test_dir/expected"
"$program" "$test_dir/input" 's/^/> /'
check_file "$test_dir/expected" "$test_dir/input"

# Добавление текста в конец строки.
printf 'one\ntwo' > "$test_dir/input"
printf 'one!\ntwo!' > "$test_dir/expected"
"$program" "$test_dir/input" 's/$/!/'
check_file "$test_dir/expected" "$test_dir/input"

# Пустая замена удаляет найденный фрагмент.
printf 'old middle old\n' > "$test_dir/input"
printf ' middle \n' > "$test_dir/expected"
"$program" "$test_dir/input" 's/old//'
check_file "$test_dir/expected" "$test_dir/input"

# Если совпадений нет, файл остаётся таким же.
printf 'abc\n123\n' > "$test_dir/input"
printf 'abc\n123\n' > "$test_dir/expected"
"$program" "$test_dir/input" 's/XYZ/N/'
check_file "$test_dir/expected" "$test_dir/input"

# Проверка пустого файла.
: > "$test_dir/input"
: > "$test_dir/expected"
"$program" "$test_dir/input" 's/a/b/'
check_file "$test_dir/expected" "$test_dir/input"

# Пустое совпадение: xxa превращается в -a-.
printf 'xxa' > "$test_dir/input"
printf '%s' '-a-' > "$test_dir/expected"
"$program" "$test_dir/input" 's/x*/-/'
check_file "$test_dir/expected" "$test_dir/input"

# Пустой файл остаётся пустым после любой команды.
: > "$test_dir/input"
: > "$test_dir/expected"
"$program" "$test_dir/input" 's/^/>/'
check_file "$test_dir/expected" "$test_dir/input"

# Пустая строка (один перевод строки) получает знак в начале.
printf '\n' > "$test_dir/input"
printf '>\n' > "$test_dir/expected"
"$program" "$test_dir/input" 's/^/>/'
check_file "$test_dir/expected" "$test_dir/input"


# Замена ищет совпадения только в исходной строке, а не в уже вставленном тексте.
printf 'aba' > "$test_dir/input"
printf 'aabaa' > "$test_dir/expected"
"$program" "$test_dir/input" 's/a/aa/'
check_file "$test_dir/expected" "$test_dir/input"

# Длинная строка не обрезается фиксированным буфером.
head -c 100000 /dev/zero | tr '\000' 'a' > "$test_dir/input"
head -c 100000 /dev/zero | tr '\000' 'b' > "$test_dir/expected"
"$program" "$test_dir/input" 's/a/b/'
check_file "$test_dir/expected" "$test_dir/input"

# Пустой шаблон и неправильное регулярное выражение должны дать ошибку,
# а исходный файл при этом должен остаться без изменений.
printf 'keep this text\n' > "$test_dir/input"
check_error "$test_dir/input" 's//x/'
check_error "$test_dir/input" 's/[/x/'
check_error "$test_dir/input" '//d'



# У файла с правами только на чтение сохраняются прежние права.
printf 'readonly text\n' > "$test_dir/input"
chmod 444 "$test_dir/input"
"$program" "$test_dir/input" 's/readonly/changed/'
printf 'changed text\n' > "$test_dir/expected"
check_file "$test_dir/expected" "$test_dir/input"
if [ "$(stat -c '%a' "$test_dir/input")" != "444" ]; then
    echo "Не сохранились права исходного файла" >&2
    exit 1
fi
passed=$((passed + 1))
chmod 644 "$test_dir/input"

# Если нет прав создать временный файл, исходник должен остаться прежним.
if [ "$(id -u)" -ne 0 ]; then
    mkdir "$test_dir/locked"
    printf 'keep this file\n' > "$test_dir/locked/input"
    cp "$test_dir/locked/input" "$test_dir/before"
    chmod 555 "$test_dir/locked"

    if "$program" "$test_dir/locked/input" 's/keep/change/' >/dev/null 2>&1; then
        chmod 755 "$test_dir/locked"
        echo "Ожидалась ошибка записи во временный файл" >&2
        exit 1
    fi

    cmp "$test_dir/before" "$test_dir/locked/input"
    chmod 755 "$test_dir/locked"
    passed=$((passed + 1))
else
    echo "Проверка прав записи пропущена при запуске от root"
fi

# Неверное количество аргументов.
if "$program" >/dev/null 2>&1; then
    echo "Ожидалась ошибка аргументов" >&2
    exit 1
fi
passed=$((passed + 1))

echo "Все тесты пройдены: $passed"
