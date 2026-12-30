# used by flash.sh and wifi.sh: esptool and mklittlefs in build/, nothing on the system changes
R="$(cd "$(dirname "$0")/.." && pwd)"; B="$R/build"; PORT="${1:-/dev/ttyACM0}"
[ -e "$PORT" ] || { echo "no board at $PORT (another port: $0 PORT)"; exit 1; }
[ -w "$PORT" ] || { echo "no permission for $PORT: on Linux your user has to be in the group of the port (often dialout)"; exit 1; }
mkdir -p "$B"
[ -x "$B/venv-flash/bin/esptool.py" ] || { echo "first run: getting esptool"
    python3 -m venv "$B/venv-flash"; "$B/venv-flash/bin/pip" install -q 'esptool==4.8.1'; }
esp() { "$B/venv-flash/bin/python" "$B/venv-flash/bin/esptool.py" --chip esp32s3 --port "$PORT" --baud 921600 "$@"; }
