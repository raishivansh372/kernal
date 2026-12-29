# Fable Safety Guard — sourced by every interactive root shell.
# Goal: root stays free, but accidental brick-prone raw writes are blocked.
FABLE_GUARD_STATE="${FABLE_GUARD_STATE:-on}"
FABLE_ALLOW_DANGER="${FABLE_ALLOW_DANGER:-0}"

fable-guard() {
    case "${1:-status}" in
        status)
            echo "[Fable Guard] state=$FABLE_GUARD_STATE allow_danger=$FABLE_ALLOW_DANGER"
            echo "[Fable Guard] protected: /dev/vda* /dev/sd* /dev/mmcblk* /dev/nvme* /dev/block/* /dev/mapper/*"
            ;;
        on) FABLE_GUARD_STATE=on; echo "[Fable Guard] enabled" ;;
        off) FABLE_GUARD_STATE=off; echo "[Fable Guard] disabled (shell-local)" ;;
        allow-danger)
            export FABLE_ALLOW_DANGER=1
            echo "[Fable Guard] danger override ENABLED for this shell (raw writes allowed)"
            ;;
        *)
            echo "Usage: fable-guard [status|on|off|allow-danger]"
            ;;
    esac
}

_fable_protected() {
    case "$1" in
        /dev/vda|/dev/vda*|/dev/sd*|/dev/mmcblk*|/dev/nvme*|/dev/block/*|/dev/mapper/*)
            return 0 ;;
        *) return 1 ;;
    esac
}

dd() {
    if [ "$FABLE_GUARD_STATE" = on ] && [ "$FABLE_ALLOW_DANGER" != 1 ]; then
        for _fable_a in "$@"; do
            case "$_fable_a" in
                of=*)
                    _fable_t="${_fable_a#of=}"
                    if _fable_protected "$_fable_t"; then
                        echo "[Fable Guard] BLOCKED: raw write to protected device '$_fable_t'." >&2
                        echo "[Fable Guard] Anti-brick guard active. Override: fable-guard allow-danger" >&2
                        return 1
                    fi
                    ;;
            esac
        done
    fi
    command dd "$@"
}

rm() {
    if [ "$FABLE_GUARD_STATE" = on ] && [ "$FABLE_ALLOW_DANGER" != 1 ]; then
        _fable_rf=0
        for _fable_a in "$@"; do
            case "$_fable_a" in -rf|-fr) _fable_rf=1 ;; esac
        done
        if [ "$_fable_rf" = 1 ]; then
            for _fable_a in "$@"; do
                case "$_fable_a" in
                    /|/system|/system/*|/vendor|/vendor/*|/boot|/boot/*|/dev/block|/dev/block/*)
                        echo "[Fable Guard] BLOCKED: destructive rm on '$_fable_a'." >&2
                        return 1
                        ;;
                esac
            done
        fi
    fi
    command rm "$@"
}

export FABLE_GUARD_STATE FABLE_ALLOW_DANGER
