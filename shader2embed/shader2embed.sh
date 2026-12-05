#!/bin/sh

TMP_IN="./tmp_in.txt"
TMP_OUT="./tmp_out.txt"

print_remove_garbage() {
	if printf "%s\n" "$1" | grep -q "[^[:space:]]"; then
		printf "%s\n" "$1" | sed "s/\/\/.*$//g; s/    /\t/g"
	fi
}

process_include() {
	if [ ! -f "$1" ]; then
		echo "$0: File $1 does not exist."
		exit 1
	fi

	basedir=$(dirname $1)
	
	cp $1 $TMP_IN
	
	while grep -q "#include" $TMP_IN; do
		rm -f $TMP_OUT
	
		while IFS="" read -r line || [ -n "$line" ]; do
			if printf "%s\n" "$line" | grep -q "#include"; then
				include_file=$(printf "%s\n" "$line" | cut -d '"' -f2)
				include_file="$basedir/$include_file"
	
				if [ ! -f "$include_file" ]; then
					echo "$include_file does not exist."
					exit 1
				fi
	
				cat "$include_file" >> $TMP_OUT
			else
				print_remove_garbage "$line" >> $TMP_OUT
			fi
		done < $TMP_IN
	
		mv $TMP_OUT $TMP_IN
	done
	
	while IFS="" read -r line || [ -n "$line" ]; do
		if [ -n "$line" ]; then
			print_remove_garbage "$line"
		fi
	done < $TMP_IN
	
	rm -f $TMP_IN
}

data_to_c_style_str() {
	while IFS="" read -r line || [ -n "$line" ]; do
		transformed_line=$(printf "%s\n" "$line" | sed 's/\\/\\\\/g; s/"/\\"/g')
		printf "\"%s\\\n\"\n" "$transformed_line"
	done
}

for arg do
	str_name=$(basename "$arg" | sed "s/\./_/g")
	printf "static const char *%s =\n" "$str_name"
	process_include "$arg" | data_to_c_style_str
	printf ";\n\n"
done
