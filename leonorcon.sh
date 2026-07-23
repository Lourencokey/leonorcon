#!/bin/bash

set -e

SCAN_TIMEOUT=30

log() {
    echo "[$(date +'%Y-%m-%d %H:%M:%S')] $1"
}

err() {
    echo "[$(date +'%Y-%m-%d %H:%M:%S')] $1" >&2
}

log "Discovering previously paired Joy-Cons..."
LEFT_MAC=$(timeout 3 bluetoothctl devices Paired | grep "Joy-Con (L)" | awk '{print $2}')
RIGHT_MAC=$(timeout 3 bluetoothctl devices Paired | grep "Joy-Con (R)" | awk '{print $2}')

if [ -z "$LEFT_MAC" ] || [ -z "$RIGHT_MAC" ]; then
    err "Error: One or both Joy-Cons have not been paired before."
    err "Please pair them manually once using your system's Bluetooth settings."
    err "After that, you can use this tool for quick re-pairing."
    exit 2
fi

log "MAC_LEFT_FOUND:$LEFT_MAC"
log "MAC_RIGHT_FOUND:$RIGHT_MAC"

log "Cleaning up old profiles..."
bluetoothctl remove $LEFT_MAC >/dev/null 2>&1
bluetoothctl remove $RIGHT_MAC >/dev/null 2>&1

log "Attempting to pair, trust, and connect..."

expect << EOF
set timeout $SCAN_TIMEOUT

# Tcl helper procedure to grab the current timestamp
proc get_time {} {
    return [clock format [clock seconds] -format "%Y-%m-%d %H:%M:%S"]
}

spawn bluetoothctl
expect "> "

send "agent on\r"
expect "Agent registered"
send "default-agent\r"
expect "Default agent request successful"
send "scan on\r"
expect "Discovery started"

# --- ASYNC INTERLEAVED POLLING ---
set left_done 0
set right_done 0
set retries 0

# Track the order of connection to match the hid-nintendo driver's LED assignment
set player_count 1
set left_player 1
set right_player 2

while {\$left_done == 0 || \$right_done == 0} {
    if {\$left_done == 0} {
        send "pair $LEFT_MAC\r"
        expect {
            "Pairing successful" {
                send "trust $LEFT_MAC\r"
                expect "trust succeeded"
                send "connect $LEFT_MAC\r"
                expect "Connection successful"
                set left_player \$player_count
                incr player_count
                set left_done 1
                # Output immediately upon success with timestamp
                send_user "\n\[[get_time]\] PLAYER_LEFT_FOUND:\$left_player\n"
            }
            "not available" { }
        }
    }
    
    if {\$right_done == 0} {
        send "pair $RIGHT_MAC\r"
        expect {
            "Pairing successful" {
                send "trust $RIGHT_MAC\r"
                expect "trust succeeded"
                send "connect $RIGHT_MAC\r"
                expect "Connection successful"
                set right_player \$player_count
                incr player_count
                set right_done 1
                # Output immediately upon success with timestamp
                send_user "\n\[[get_time]\] PLAYER_RIGHT_FOUND:\$right_player\n"
            }
            "not available" { }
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