#!/bin/bash
g_rockit_root=./
func_find_root() {
    identifier=".git"
    current_dir=$(pwd)

    while true; do
        if [ -e "$current_dir/$identifier" ]; then
            # echo "Found project root at: $current_dir"
            g_rockit_root=$current_dir
            break
        else
            if [ "$current_dir" = "/" ]; then
                echo "Project root not found."
                break
            fi

            current_dir=$(dirname "$current_dir")
        fi
    done
}

func_check_style() {
    result=0
    if [ $# -gt 0 ]; then
        check_dir=("$@")
    else
        check_dir=("src" "tests")
    fi

    for dir in ${check_dir[@]}
    do
        # check specified directory c/h
        find ${g_rockit_root}/${dir} -type f | grep -E "\.(c|h)$" | \
            xargs ${g_rockit_root}/tools/codestyle/checkpatch.pl --no-tree \
            --max-line-length=100 --quiet --tab-size 4 -f --ignore \
            LEADING_SPACE,CODE_INDENT,NEW_TYPEDEFS,CONSTANT_COMPARISON,INITIALISED_STATIC,USE_FUNC,MACRO_WITH_FLOW_CONTROL,COMPLEX_MACRO,WEAK_DECLARATION,TRAILING_SEMICOLON
        result=$((${result} | $?))
    done

    return ${result}
}

func_find_root
func_check_style "$@"
