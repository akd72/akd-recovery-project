#!/sbin/sh
# AKD Recovery Project - Pre-Flash Undo Hook
# Usage:
#   akd_undo.sh backup <partition>   (ex: boot, dtbo, vbmeta)
#   akd_undo.sh restore

UNDO_DIR="/data/recovery_undo"
SLOT=$(getprop ro.boot.slot_suffix)
mkdir -p "$UNDO_DIR"

backup_partition() {
    PART=$1
    TARGET="/dev/block/by-name/${PART}${SLOT}"

    if [ -e "$TARGET" ]; then
        echo "[AKD Undo] Backing up ${PART}${SLOT}..."
        dd if="$TARGET" of="$UNDO_DIR/${PART}_last.img" bs=4M status=none
        echo "$PART" > "$UNDO_DIR/last_part.txt"
        echo "$SLOT" > "$UNDO_DIR/last_slot.txt"
        echo "[AKD Undo] Backup saved."
    else
        echo "[AKD Undo] Partition $TARGET not found!"
        exit 1
    fi
}

restore_last() {
    if [ ! -f "$UNDO_DIR/last_part.txt" ]; then
        echo "[AKD Undo] No backup found to undo."
        exit 1
    fi

    PART=$(cat "$UNDO_DIR/last_part.txt")
    SAVED_SLOT=$(cat "$UNDO_DIR/last_slot.txt")
    IMG="$UNDO_DIR/${PART}_last.img"
    TARGET="/dev/block/by-name/${PART}${SAVED_SLOT}"

    if [ -f "$IMG" ] && [ -e "$TARGET" ]; then
        echo "[AKD Undo] Restoring ${PART}${SAVED_SLOT}..."
        dd if="$IMG" of="$TARGET" bs=4M status=none
        sync
        echo "[AKD Undo] Undo complete! You can reboot now."
    else
        echo "[AKD Undo] Restore failed: image or target missing."
        exit 1
    fi
}

case "$1" in
    backup)
        backup_partition "$2"
        ;;
    restore)
        restore_last
        ;;
    *)
        echo "Usage: $0 {backup <partition>|restore}"
        exit 1
        ;;
esac
