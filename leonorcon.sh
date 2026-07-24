#!/bin/bash
set -e
export TERM=dumb
export NO_COLOR=1
SCAN_TIMEOUT=30

log() { echo "[$(date +'%Y-%m-%d %H:%M:%S')] $1"; }
err() { echo "[$(date +'%Y-%m-%d %H:%M:%S')] $1" >&2; }

log "Discovering paired Nintendo/Gamepad devices..."
mapfile -t PAIRED_MACS < <(bluetoothctl devices Paired | grep -iE "Joy-Con|Pro Controller|Nintendo" | awk '{print $2}')
mapfile -t PAIRED_NAMES < <(bluetoothctl devices Paired | grep -iE "Joy-Con|Pro Controller|Nintendo" | cut -d ' ' -f 3-)

if [ ${#PAIRED_MACS[@]} -eq 0 ]; then
    err "Error: No matching controllers found in paired Bluetooth devices."
    exit 2
fi

for i in "${!PAIRED_MACS[@]}"; do
    log "DEVICE_FOUND|${PAIRED_MACS[$i]}|${PAIRED_NAMES[$i]}"
    bluetoothctl remove "${PAIRED_MACS[$i]}" >/dev/null 2>&1 || true
done

log "Attempting to pair, trust, and connect..."

expect << EOF
set timeout $SCAN_TIMEOUT

proc get_time {} {
    return [clock format [clock seconds] -format "%Y-%m-%d %H:%M:%S"]
}

spawn bluetoothctl
expect -re ".*"

send "agent on\r"
expect {
    "Agent registered" { }
    "Agent is already registered" { }
}

send "default-agent\r"
expect "Default agent request successful"

send "scan on\r"
expect "Discovery started"

set macs { ${PAIRED_MACS[*]} }
array set done_macs {}

foreach mac \$macs {
    set done_macs(\$mac) 0
}

set player_count 1
set retries 0
set all_done 0

while {\$all_done == 0} {
    set all_done 1
    foreach mac \$macs {
        if {\$done_macs(\$mac) == 0} {
            set all_done 0
            send "pair \$mac\r"
            expect {
                "Confirm passkey" {
                    send "yes\r"
                    exp_continue
                }
                "Enter PIN code" {
                    send "0000\r"
                    exp_continue
                }
                "Pairing successful" {
                    send "trust \$mac\r"
                    expect -re "(trust succeeded|already trusted)"
                    send "connect \$mac\r"
                    expect -re "(Connection successful|already connected)"
                    set done_macs(\$mac) 1
                    send_user "\n\[[get_time]\] PLAYER_CONNECTED|\$mac|\$player_count\n"
                    incr player_count
                }
                "Failed to pair" { }
                "not available" { }
            }
        }
    }
    
    incr retries
    if {\$retries > 200} { break }
    sleep 0.1
}

send "scan off\r"
expect "Discovery stopped"
send "exit\r"
expect eof
EOF

log "Done!"