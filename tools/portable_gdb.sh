#!/bin/bash
# Where the portable program crashes on Linux: portable_gdb.sh <launcher options>
# (tools/portable_launcher.py's, without --program), S3RE_SIMULATE=1 as in simulate.py;
# otherwise the game's window is on a screen of its own (virtual_screen.py).
folder=$(mktemp -d)
cp "${S3RE_PROGRAM:-$HOME/s3re/build/linux/bin/s3re}" "$folder/program"
cat > "$folder/s3re" <<X
#!/bin/bash
exec gdb -q -batch -ex "handle SIGPIPE nostop noprint" -ex run -ex bt -ex "info registers" -ex "x/6i \\\$pc" --args "$folder/program" "\$@"
X
chmod +x "$folder/s3re"
timeout 120 python3 "$(dirname "$0")/virtual_screen.py" python3 "$(dirname "$0")/portable_launcher.py" --program "$folder/s3re" "$@"
tail -5 "$folder/s3re.log"
