#!/usr/bin/env bash
# Оставьте сервер запущенным. Во втором окне Git Bash выполните bash test.sh.
set -eu
base=http://127.0.0.1:8080
api=/api/v1/factorial
passed=0

check() {
    local expected="$1" data="$2" detail="$3" method="${4:-POST}"
    local type="${5:-application/json}" path="${6:-$api}"
    local raw code json digits
    raw=$(curl --noproxy '*' -sS --max-time 10 -X "$method" \
        -H "Content-Type: $type" --data-raw "$data" -w '%{http_code}' "$base$path") ||
        { echo 'Нет соединения. Сначала запустите сервер.'; exit 1; }
    code="${raw: -3}"
    json="${raw%???}"
    if [[ "$code" != "$expected" ]]; then
        echo "Ошибка HTTP. $method $path $data -> $code $json, ожидался $expected"
        exit 1
    fi
    if [[ "$detail" == digits ]]; then
        digits="${json#'{"data":{"factorial":"'}"
        digits="${digits%'"}}'}"
        if [[ ${#digits} != 2568 || ! "$digits" =~ ^[0-9]+$ || "$digits" != 40238726007709377354* ]]; then
            echo "Неверное значение 1000!"
            exit 1
        fi
    elif [[ "$expected" == 200 ]]; then
        [[ "$json" == '{"data":{"factorial":"'"$detail"'"}}' ]] ||
            { echo "Неверный результат для $data -> $json"; exit 1; }
    else
        [[ "$json" == '{"error":"'"$detail"'"}' ]] ||
            { echo "Неверное описание ошибки для $data -> $json"; exit 1; }
    fi
    passed=$((passed + 1))
    printf '%2d. OK  %s %-21s %-22.22s HTTP %s\n' "$passed" "$method" "$path" "$data" "$code"
}

range='Введите целое число от 0 до 1000.'
syntax='Укажите одно поле n с целым числом.'
check 200 '{"n":0}' 1
check 200 '{"n":1}' 1
check 200 '{"n":5}' 120
check 200 '{"n":10}' 3628800
check 200 '{"n":21}' 51090942171709440000
check 200 '{"n":1000}' digits
check 400 '{"n":-1}' "$range"
check 400 '{"n":1001}' "$range"
check 400 '{"n":2.5}' "$syntax"
check 400 '{"n":"5"}' "$syntax"
check 400 '{"n":true}' "$syntax"
check 400 '{}' "$syntax"
check 400 '{' "$syntax"
check 400 '{"n":5,"n":6}' "$syntax"
check 404 '{"n":5}' 'Путь не найден.' POST application/json /api/v1/unknown
check 405 '' 'Используйте POST.' GET
check 413 "$(printf '%0257d' 0)" 'Тело запроса больше 256 байт.'
check 415 '{"n":5}' 'Нужен тип application/json.' POST text/plain
printf 'Пройдено %s из 18 проверок.\n' "$passed"
