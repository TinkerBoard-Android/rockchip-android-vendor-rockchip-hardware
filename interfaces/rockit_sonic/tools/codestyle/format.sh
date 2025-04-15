#!/bin/sh
g_rockit_root=$(pwd)

# cd rockit root directory
cd $g_rockit_root

# format DOS characters and file permissions
format_code_file_mode() {
    file_ext_dos="\.(c|cpp|h|txt|cmake|sh)$"
    file_ext_permission="\.(c|cpp|h|txt|cmake|md|config)$"

    git status -s | grep -E "^A|^M" | grep -E ${file_ext_dos} | awk '{print $2}' | xargs -r fromdos
    git status -s | grep -E "^A|^M" | grep -E ${file_ext_permission} | awk '{print $2}' | xargs -r chmod 644
    git status -s | grep -E "^AM|^MM" | awk '{print $2}' | xargs -r git add

    git status -s | grep -E "^R" | grep -E ${file_ext_dos} | awk '{print $4}' | xargs -r fromdos
    git status -s | grep -E "^R" | grep -E ${file_ext_permission} | awk '{print $4}' | xargs -r chmod 644
    git status -s | grep -E "^RM" | awk '{print $4}' | xargs -r git add
}

# format code style
format_code_style() {
    result=0
    find . -type f -name "*.[ch]" -exec ./tools/codestyle/checkpatch.pl --no-tree \
	    --max-line-length=100 --quiet --tab-size 4 -f --ignore \
	    LEADING_SPACE,CODE_INDENT,NEW_TYPEDEFS,CONSTANT_COMPARISON,INITIALISED_STATIC,USE_FUNC,MACRO_WITH_FLOW_CONTROL,COMPLEX_MACRO,WEAK_DECLARATION,TRAILING_SEMICOLON,SPDX_LICENSE_TAG \
	    -f {} \;
    result=$((${result} | $?))
    if [ ${result} -ne '0' ]; then
        echo "please change code style"
        exit 1
    fi
}

# format file mode
format_code_file_mode
# format code style
format_code_style
