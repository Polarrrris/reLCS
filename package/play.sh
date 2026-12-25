#!/bin/bash
# Starts GTA: Liberty City Stories. The first time it makes the game's files from the image (.iso or .chd) of your
# PlayStation 2 disc in this folder. Settings: saves/settings.txt. The log of the last start: log.txt
cd "$(dirname "$(readlink -f "$0")")" || exit 1
GAMEDIR=$PWD TITLE="GTA: Liberty City Stories"
unset LD_LIBRARY_PATH # Steam puts its own libraries there
export LCS_DATA=$GAMEDIR/data LCS_SAVE=$GAMEDIR/saves RW_VK_CACHE_DIR=$GAMEDIR/cache
window= # what can show a message: zenity, kdialog, or only the terminal
if [ -n "$DISPLAY$WAYLAND_DISPLAY" ]; then window=$(command -v zenity || command -v kdialog); window=${window##*/}; fi

message() { # TEXT [SECONDS]: shows it until it's closed, or so long
	echo "$1" >&3
	case $window in
	zenity) zenity --info --no-markup --width=420 --title="$TITLE" --text="$1" ${2:+--timeout=$2} 2> /dev/null ;;
	kdialog) if [ -n "$2" ]; then kdialog --title "$TITLE" --passivepopup "$1" "$2"; else kdialog --title "$TITLE" --msgbox "$1"; fi 2> /dev/null ;;
	esac
}
progress= # the progress window, zenity only
end_progress() { [ -z "$progress" ] || { echo 100 >&4; exec 4>&-; wait "$progress"; progress=; }; }
disc_say() { # MESSAGE [SECONDS] [PERCENT], called by disc.sh
	if [ -z "$3" ]; then
		end_progress
		case $1 in *ready*) message "$1" 6 ;; *) message "$1" ;; esac
	elif [ "$window" = zenity ]; then
		if [ -z "$progress" ]; then
			exec 4> >(exec zenity --progress --no-cancel --auto-close --width=420 --title="$TITLE" --text="$1" 2> /dev/null)
			progress=$!
		fi
		echo "$3" >&4
		echo "$1" >&3
	elif [ "$3" = 0 ]; then
		message "$1" 10
	else
		echo "$1" >&3
	fi
}

exec 3>&1
[ -f log.txt ] && mv -f log.txt log-before.txt
exec > log.txt 2>&1
trap '' PIPE # the progress window was closed: go on without it
if [ ! -f data/DATA/MAIN.SCM ] || [ ! -d data/AUDIO/MUSIC ]; then
	source ./disc.sh
	DISC_ID=SLUS_214.23 DISC_MB=1810 DISC_TO=$GAMEDIR/data DISC_LAST=DATA DISC_WHERE="the folder $GAMEDIR"
	disc_make() { ./ps2disc files "$1" "$2" MOVIES; } # the movies aren't played
	disc_import || exit 1
fi
mkdir -p saves cache
[ "$XDG_CURRENT_DESKTOP" != gamescope ] || export LCS_FULLSCREEN=1 # Game Mode of the Steam Deck
ulimit -c 0
start=$SECONDS
./reLCS; code=$?
[ $code = 0 ] || [ $((SECONDS - start)) -gt 15 ] || message "The game could not start. If this is about Vulkan, your graphics card may need another driver. The end of $GAMEDIR/log.txt:

$(tail -n 3 log.txt | cut -c 1-300)"
exit $code
