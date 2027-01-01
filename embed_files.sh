#!/bin/bash

#
# This script walks through the assets folder and minifys all JS, HTML, CSS and SVG files. It also generates
# the corresponding constants that are added to the data.h file on esp8266_deauther folder.
#
# @Author Erick B. Tedeschi < erickbt86 [at] gmail [dot] com >
# @Author Wandmalfarbe https://github.com/Wandmalfarbe
#
# See: https://github.com/letscontrolit/ESPEasy/issues/1671#issuecomment-415144898

# Minifying is done locally, using these npm packages. Requires Node.js to be installed, npx downloads the packages on first use.
# - JS:   https://github.com/terser/terser
# - CSS:  https://github.com/clean-css/clean-css-cli
# - HTML: https://github.com/terser/html-minifier-terser
# - SVG:  https://github.com/svg/svgo

if ! command -v npx > /dev/null; then
	echo "npx not found, please install Node.js"
	exit 1
fi

cd static || exit 1
outputfile="$(pwd)/data_h_temp"
rm -f "$outputfile"

# Unique temporary file, removed when the script ends
converted=$(mktemp) || exit 1
trap 'rm -f "$converted"' EXIT

# Usage: minify <file> <npm package> [<arguments>]
function minify {
	file=$1
	shift
	if ! npx --yes "$@" > "$converted" || [[ ! -s "$converted" ]]; then
		echo "can not minify $file"
		exit 1
	fi
}

function minify_html {
	minify "$1" html-minifier-terser@7 --collapse-whitespace --remove-comments --remove-redundant-attributes --remove-script-type-attributes --use-short-doctype --minify-css true --minify-js true "$1"
}

function minify_css {
	minify "$1" clean-css-cli@5 "$1"
}

function minify_js {
	minify "$1" terser@5 "$1" --compress --mangle
}

function minify_svg {
	minify "$1" svgo@3 -i "$1" -o -
}

function ascii2hexCstyle { # fold at column 135 so VSCode can 'color-highlight' the array
	file_name=$(constFileName $1)
	result=$(cat "$converted" | hexdump -ve '1/1 "0x%.2x,"')
	result=$(echo $result | sed 's/,$//' | fold -w 135)
	echo "static const char DATA_${file_name}[] PROGMEM = {"
	echo "$result,0"
	echo "};"
	echo
	echo
}

# split text in 132 character chunks, replace \ by \\, replace " by ', replace temp linebreak by real linebreak, wrap in quoted PROGMEM char array
function ascii2stringCstyle {
	file_name=$(constFileName $1)
	result=$(cat "$converted")
	# s/\"/\\\"/g # double-quote " to escaped double-quote \", can use for .js but increases byte count
	# s/\"/'"'"'/g # replace double-quote by single-quote, in a single-quoted string, can not be used for js
	result=$(echo $result | sed -r 's/(.{132})/\1\x02/g; s/\\/\\\\/g; s/\"/'"'"'/g; s/\x02/\"\n\"/g')
	echo "static const char DATA_${file_name}[] PROGMEM = {"
	echo "\"$result\""
	echo "};"
	echo
	echo
}

function constFileName {
	extension=$(echo $1 | egrep -io "(json|svg|css|js|html)$" | tr "[:lower:]" "[:upper:]")
	file=$(echo $1 | sed 's/\.json//; s/\.svg//; s/\.css//; s/\.html//; s/\.js//; s/\.\///' | tr '/' '_' | tr '.' '_' | tr '-' '_' | tr "[:lower:]" "[:upper:]")
	underscore="_"
	echo $file$underscore$extension
}
function keepMinifiedFile {
	file=$1
	file=$( echo $file | sed -r 's/^(.*)\.(.*?)$/\1.min.\2/' )
	cp "$converted" $file
	echo "  Keeps Minified file as: $file"
}


file_list=$(find . -type f)

for file in $file_list; do
	echo "Processing: $file"
	file_name=$(constFileName $file)
	echo "  Array Name: $file_name"

	if [[ "$file" == *.min.js ]]; then
		echo "  JS already minified"
		cat $file > "$converted"
		ascii2hexCstyle $file >> $outputfile
	elif [[ "$file" == *.js ]]; then
		echo "  JS minify"
		minify_js $file
		ascii2hexCstyle $file >> $outputfile
	elif [[ "$file" == *.min.css ]]; then
		echo "  CSS already minified"
		cat $file > "$converted"
		ascii2stringCstyle $file >> $outputfile
	elif [[ "$file" == *.css ]]; then
		echo "  CSS minify"
		minify_css $file
		keepMinifiedFile $file
		ascii2stringCstyle $file >> $outputfile
	elif [[ "$file" == *.html ]]; then
		echo "  HTML minify"
		minify_html $file
		ascii2hexCstyle $file >> $outputfile
	elif [[ "$file" == *.svg ]]; then
		echo "  SVG minify"
		minify_svg $file
		ascii2hexCstyle $file >> $outputfile
	else
		echo "  without minifier"
		cat $file > "$converted"
		ascii2hexCstyle $file >> $outputfile
	fi
	echo ""
	sleep 1
done
cd ..
