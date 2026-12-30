#!/bin/bash
# Starts GTA: Liberty City Stories. The first time it makes the game's files from the image (.iso or .chd) of your
# PlayStation 2 disc in this folder. Settings: saves/settings.txt. The log of the last start: log.txt
cd "$(dirname "$(readlink -f "$0")")" || exit 1
GAMEDIR=$PWD TITLE="GTA: Liberty City Stories" ISSUES=https://github.com/Polarrrris/reLCS/issues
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

encode() { # TEXT: for an address on the web. Only ASCII: half a letter at the end of a line would make the address invalid
	local LC_ALL=C o= c i
	for ((i = 0; i < ${#1}; i++)); do
		c=${1:i:1}
		case $c in [a-zA-Z0-9.~_-]) o+=$c ;; *) printf -v c %d "'$c"; c=$((c & 255)); [ $c -lt 128 ] || c=63; printf -v c %%%02X $c; o+=$c ;; esac
	done
	echo "$o"
}
stopped() { # SECONDS: the game has ended with an error. Says so, and opens a report on GitHub if the player wants to
	local text before why gpu report
	before=$(sed '/^CRASH /,$d' log.txt | grep -a . | tail -n 3 | cut -c 1-300)
	before=${before//"$GAMEDIR"/.}; [ ${#HOME} -lt 3 ] || before=${before//"$HOME"/\~}
	why=$(cut -c 1-120 <<< "$before"; sed -n '/^CRASH /,$p' log.txt | head -n 25)
	gpu=$(sed -n 's/^Vulkan device: //p' log.txt | head -n 1)
	text="The game has stopped because of an error."
	[ "$1" -gt 15 ] || text=$'The game could not start. If this is about Vulkan, your graphics card may need another driver.\n\n'$before
	text+=$'\n\n'
	if [ -z "$window" ] || [ "$XDG_CURRENT_DESKTOP" = gamescope ] || ! command -v xdg-open > /dev/null; then # no browser in Game Mode
		message "${text}Please report it, with the file $GAMEDIR/log.txt: $ISSUES" 30
		return
	fi
	text+=$'Do you want to report it? A page on GitHub opens, already filled in. Nothing is published until you send it.\n\nPlease also add log.txt from the folder that opens.'
	echo "$text" >&3
	if [ "$window" = zenity ]; then zenity --question --no-markup --width=480 --title="$TITLE" --text="$text" --ok-label="Report" --cancel-label="Close" 2> /dev/null
	else kdialog --title "$TITLE" --yes-label "Report" --no-label "Close" --yesno "$text" 2> /dev/null; fi || return
	report="$ISSUES/new?template=problem.yml&title=$(encode "The game stopped: ")&version=$(encode "$VERSION")&system=$(encode "$SYSTEM${gpu:+, $gpu}")&log=$(encode "${why:0:900}")"
	xdg-open "$GAMEDIR" > /dev/null 2>&1 & # some wait until it is closed
	xdg-open "$report" > /dev/null 2>&1 &
}

exec 3>&1
[ -f log.txt ] && mv -f log.txt log-before.txt
exec > log.txt 2>&1
VERSION=$(cat version.txt 2> /dev/null) SYSTEM=$(. /etc/os-release 2> /dev/null; echo "${PRETTY_NAME:-Linux}, $(uname -srm)${XDG_CURRENT_DESKTOP:+, $XDG_CURRENT_DESKTOP}${XDG_SESSION_TYPE:+ $XDG_SESSION_TYPE}")
echo "$VERSION | $SYSTEM"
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
case $code in
0 | 129 | 130 | 137 | 143) ;; # it has ended, or somebody ended it
*) stopped $((SECONDS - start)) ;;
esac
exit $code
