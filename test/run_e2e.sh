#!/usr/bin/env bash

set -uo pipefail

RESET='\033[0m'
RED='\033[1;31m'
RED_THIN='\033[0;31m'
GREEN='\033[1;32m'
GREEN_THIN='\033[0;32m'
YELLOW='\033[1;33m'
YELLOW_THIN='\033[0;33m'
WHITE_BOLD='\033[1;39m'
CYAN='\033[1;36m'
BOLD='\033[1m'
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TESTS_DIR="${SCRIPT_DIR}/e2e"
TESTS_FILE="${TESTS_DIR}/tests.txt"
DELIMITER="::"
FT_CMD="${FT_LS_BIN:-${SCRIPT_DIR}/../ft_ls}"
MODEL_LS_BIN="$(uname -s | grep -q 'Darwin' && printf '%s' 'gls' || printf '%s' 'ls')"
COLOR_PALETTE='fi=00:di=01;34:ln=01;36:or=40;31;01:mi=40;31;01:pi=40;33:so=01;35:bd=40;33;01:cd=40;33;01:su=37;41:sg=30;43:tw=30;42:ow=34;42:st=37;44:ex=01;32:ca=0:mh=0'
COLOR_PALETTE+=':*.7z=01;31:*.gz=01;31:*.rar=01;31:*.tar=01;31:*.zip=01;31'
COLOR_PALETTE+=':*.gif=01;35:*.jpeg=01;35:*.jpg=01;35:*.mp4=01;35:*.png=01;35:*.ppm=01;35'
COLOR_PALETTE+=':*.aac=00;36:*.flac=00;36:*.mp3=00;36:*.ogg=00;36:*.wav=00;36'
COLOR_PALETTE+=':*.bak=00;90:*.old=00;90:*.swp=00;90:*.tmp=00;90:*~=00;90'

trim() {
    local value="$1"
    value="${value#"${value%%[![:space:]]*}"}"
    value="${value%"${value##*[![:space:]]}"}"
    printf '%s' "$value"
}

print_pass() {
    printf '%b[✔] %b%s%b\n' "${GREEN}" "${GREEN_THIN}" "$1" "${RESET}"
}

print_fail() {
    printf '%b[✘] %s%b\n' "${RED}" "$1" "${RESET}"
}

print_info() {
    printf '%b%s%b\n' "${RESET}" "$1" "${RESET}"
}

print_summary() {
    printf '%bSummary: %d tests executed, %d passed, %d failed%b\n' "${YELLOW}" "$1" "$2" "$3" "${RESET}"
}

set_test_acl() {
    if ! setfacl -m "$1" "$2"; then
        printf '%b[ERROR] Could not set ACL on %s%b\n' "${RED}" "$2" "${RESET}" >&2
        return 1
    fi
}

prepare_color_fixtures() {
    mkdir -p color-cases/dirs/{shared,standard,sticky,writable} color-cases/suffixes || return 1
    chmod 1777 color-cases/dirs/shared &&
        chmod 0755 color-cases/dirs/standard &&
        chmod 1755 color-cases/dirs/sticky &&
        chmod 0777 color-cases/dirs/writable || return 1
    touch color-cases/plain color-cases/program color-cases/hardlink &&
        chmod 0755 color-cases/program &&
        ln color-cases/hardlink color-cases/hardlink-copy &&
        ln -s program color-cases/valid &&
        ln -s missing color-cases/orphan || return 1
    touch color-cases/suffixes/archive.{7z,gz,rar,tar,zip} \
        color-cases/suffixes/media.{gif,jpeg,jpg,mp4,png,ppm} \
        color-cases/suffixes/audio.{aac,flac,mp3,ogg,wav} \
        color-cases/suffixes/temp.{bak,old,swp,tmp} color-cases/suffixes/temp~ || return 1

    COLOR_CAP_FILE=''
    COLOR_BLOCK_DEVICE=''
    if command -v getcap >/dev/null 2>&1 &&
        [[ -n "$(getcap /usr/bin/ping 2>/dev/null)" ]]; then
        COLOR_CAP_FILE=/usr/bin/ping
    elif command -v setcap >/dev/null 2>&1; then
        touch color-cases/capability && chmod 0755 color-cases/capability || return 1
        if setcap cap_net_bind_service=ep color-cases/capability 2>/dev/null; then
            COLOR_CAP_FILE=color-cases/capability
        fi
    fi
    if mknod color-cases/block b 7 0 2>/dev/null; then
        COLOR_BLOCK_DEVICE=color-cases/block
    else
        COLOR_BLOCK_DEVICE="$(find /dev -type b -print -quit 2>/dev/null)"
    fi
    export COLOR_CAP_FILE COLOR_BLOCK_DEVICE
}

reset_access_time_fixture_dates() {
    touch -a -t 200101010000 atime-cases/{a,dir_a,dir_a/child,list/a} &&
        touch -a -t 200201010000 atime-cases/{b,dir_b,dir_b/child,list/b} &&
        touch -a -t 200101010000 atime-cases/combinations/tree/z &&
        touch -a -t 200201010000 atime-cases/combinations &&
        touch -a -t 200301010000 atime-cases/combinations/tree/a &&
        touch -a -t 200401010000 atime-cases/combinations/tree{,/z/leaf} &&
        touch -a -t 200501010000 atime-cases/combinations/tree/.h
}

prepare_access_time_fixtures() {
    mkdir -p atime-cases/{dir_a,dir_b,list} &&
        mkdir -p atime-cases/combinations/tree/z &&
        printf '%100000s' '' > atime-cases/a &&
        touch atime-cases/{b,dir_a/child,dir_b/child,list/a,list/b} &&
        touch -m -t 200401010000 atime-cases/{a,dir_a,dir_a/child,list/a} &&
        touch -m -t 200301010000 atime-cases/{b,dir_b,dir_b/child,list/b} &&
        touch atime-cases/combinations/tree/{a,.h,z/leaf} &&
        touch -m -t 200101010000 atime-cases/combinations/tree &&
        touch -m -t 200201010000 atime-cases/combinations/tree/.h &&
        touch -m -t 200301010000 atime-cases/combinations &&
        touch -m -t 200401010000 atime-cases/combinations/tree/z{,/leaf} &&
        touch -m -t 200501010000 atime-cases/combinations/tree/a &&
        reset_access_time_fixture_dates
}

prepare_test_environment() {
    # Misc. directories
    mkdir -p firstDir secondDir empty

    # Directories with misc. content
    cp -rf ../inc ./inc
    cp -rf ../src ./src
    cp -rf ../Makefile ./Makefile

    # Files with special quoting
    touch src/.hidden
    touch "'my" "'my file'" '"file"' file "file'" file2 "my file" ".hidden" ".env"
    touch my-pdf.pdf myfiñe nwl test@pdf $'tab\tfile' a "file " " "
    touch firstDir/file firstDir/file2 secondDir/file3 secondDir/file4

    # Special permission bits
    touch setuid_file setgid_file sticky_file
    chmod 4755 setuid_file
    chmod 2755 setgid_file
    chmod 1755 sticky_file

    # Temporary files to test absolute paths
    touch "/tmp/tempfile"
    mkdir -p "/tmp/tempdir"
    touch "/tmp/tempdir/file1"
    touch "/tmp/tempdir/file2"
    touch "/tmp/tempdir/file3"

    # Hidden files
    touch .hidden .hidden2
    mkdir dir_only_hidden .hiddir .hiddir2
    touch dir_only_hidden/.hidden1 dir_only_hidden/.fileee dir_only_hidden/.file2
    touch .hiddir/hidden1 .hiddir/.invis .hiddir/.invis2
    touch .hiddir2/hidden3 .hiddir2/hidden4 .hiddir2/.invis1

    # Capacity tests
    mkdir capacity/
    mkdir capacity2/
    touch "capacity/1" "capacity/2" "capacity/3" "capacity/4" "capacity/5" "capacity/6" "capacity/7" "capacity/8"
    cp capacity/* capacity2
    touch "capacity2/a" "capacity2/b" "capacity2/c" "capacity2/d" "capacity2/e" "capacity2/f" "capacity2/g" "capacity2/h"

    # Multi-column output fixtures. Longer names emulate narrower terminal widths.
    mkdir -p columns_80/subdir1 dir_normal dir_many
    touch columns_80/file1 columns_80/zz
    ln -s file1 columns_80/symlink
    touch c001 c002 c003 c004 c005 c006 c007 c008 c009 c010 c011 c012
    touch w20_000000001 w20_000000002 w20_000000003 w20_000000004 w20_000000005
    touch file_short file_medium_length file_very_long_name_for_testing_columns_extended_padding_123456
    touch b dir_normal/inside_one dir_normal/inside_two
    touch dir_many/aa dir_many/mediumxx dir_many/very_long_name_12345 dir_many/zz
    touch wrap_000000000000001 wrap_000000000000002 wrap_000000000000003
    touch wrap_000000000000004 wrap_000000000000005 wrap_000000000000006

    # Different file types
    mkdir -p firstDir/dir
    touch firstDir/file firstDir/dir/file
    ln -s file linkfile
    ln -s firstDir linkdir
    ln -s linkfile linklinkFile
    ln -s linkdir linklinkDir
    ln -s firstDir/file firstDir/fileLink
    ln -s firstDir/dir firstDir/dirLink
    ln -s noTarget brokenLink
    ln -s loop1 loop2
    ln -s loop2 loop1
    mkfifo fifo

    # Error files
    mkdir nopermdir
    touch "nopermdir/file"
    chmod 000 nopermdir

    # Distinct mtimes in the same second, plus an exact tie for sorting by name.
    mkdir mtime_dir_a mtime_dir_z
    touch mtime_file_old mtime_file_same_z mtime_file_same_a mtime_file_new
    touch mtime_dir_a/old mtime_dir_a/same_z mtime_dir_a/same_a mtime_dir_a/new
    touch mtime_dir_z/old mtime_dir_z/same_z mtime_dir_z/same_a mtime_dir_z/new
    touch -m -d 2024-01-01T00:00:00.100000001 mtime_file_old mtime_dir_a/old mtime_dir_z/old mtime_dir_a || return 1
    touch -m -d 2024-01-01T00:00:00.100000002 mtime_file_same_z mtime_file_same_a +        mtime_dir_a/{same_z,same_a} mtime_dir_z/{same_z,same_a} || return 1
    touch -m -d 2024-01-01T00:00:00.100000003 mtime_file_new mtime_dir_a/new mtime_dir_z/new mtime_dir_z || return 1

    prepare_access_time_fixtures || return 1

    # Multi-option sorting fixtures with their filesystem timestamps.
    mkdir -p multi_flag_dir/subdir
    touch multi_flag_dir/old multi_flag_dir/.hidden multi_flag_dir/new
    touch multi_flag_dir/subdir/.nested_hidden multi_flag_dir/subdir/nested

    # ACL fixtures for long-format output
    if ! command -v setfacl >/dev/null 2>&1; then
        printf '%b[ERROR] E2E ACL tests require setfacl%b\n' "${RED}" "${RESET}" >&2
        return 1
    fi

    mkdir -p acl-cases/no-acls \
        acl-cases/non-dirs \
        acl-cases/with-acls \
        acl-cases/dirs/no-acl-one \
        acl-cases/dirs/no-acl-two \
        acl-cases/dirs/acl-one \
        acl-cases/dirs/acl-two \
        acl-cases/mixed/no-acl-dir \
        acl-cases/mixed/acl-dir
    touch acl-cases/no-acls/plain
    mkdir acl-cases/no-acls/empty-dir

    touch acl-cases/with-acls/plain acl-cases/with-acls/access-acl
    mkdir acl-cases/with-acls/default-acl-dir
    set_test_acl u:65534:r-- acl-cases/with-acls/access-acl || return 1
    set_test_acl d:u:65534:rwx acl-cases/with-acls/default-acl-dir || return 1
    touch acl-cases/with-acls/default-acl-dir/inherited-acl

    touch acl-cases/non-dirs/plain-one acl-cases/non-dirs/plain-two
    touch acl-cases/non-dirs/acl-one acl-cases/non-dirs/acl-two
    set_test_acl u:65534:r-- acl-cases/non-dirs/acl-one || return 1
    set_test_acl u:65534:r-- acl-cases/non-dirs/acl-two || return 1

    touch acl-cases/dirs/no-acl-one/plain acl-cases/dirs/no-acl-two/plain
    touch acl-cases/dirs/acl-one/access-acl acl-cases/dirs/acl-two/access-acl
    set_test_acl u:65534:r-- acl-cases/dirs/acl-one/access-acl || return 1
    set_test_acl u:65534:r-- acl-cases/dirs/acl-two/access-acl || return 1
    set_test_acl d:u:65534:rwx acl-cases/dirs/acl-one || return 1
    set_test_acl d:u:65534:rwx acl-cases/dirs/acl-two || return 1

    touch acl-cases/mixed/plain acl-cases/mixed/acl-file
    truncate -s 4096 acl-cases/mixed/plain acl-cases/mixed/acl-file
    touch acl-cases/mixed/no-acl-dir/plain acl-cases/mixed/acl-dir/access-acl
    set_test_acl u:65534:r-- acl-cases/mixed/acl-file || return 1
    set_test_acl u:65534:r-- acl-cases/mixed/acl-dir/access-acl || return 1
    set_test_acl d:u:65534:rwx acl-cases/mixed/acl-dir || return 1

    mkdir -p operand-padding/wide-dir/{1,2,3,4,5,6,7,8} || return 1
    touch operand-padding/plain || return 1

    mkdir -p acl-cases/symlinks
    touch acl-cases/symlinks/target
    ln -s missing-target acl-cases/symlinks/broken
    ln -s second-hop acl-cases/symlinks/first-hop
    ln -s target acl-cases/symlinks/second-hop
    ln -s loop-two acl-cases/symlinks/loop-one
    ln -s loop-one acl-cases/symlinks/loop-two

    prepare_color_fixtures
}

remove_test_environment() {
    chmod -R 755 "${SCRIPT_DIR}/testdir"
    rm -rf "${SCRIPT_DIR}/testdir"
}

parse_test_entry() {
    local line="$1"
    local ft_cmd=""
    local model_cmd=""

    if [[ "$line" != *"${DELIMITER}"* ]]; then
        printf '%b[ERROR] Invalid test entry: %s%b\n' "${RED}" "$line" "${RESET}" >&2
        return 1
    fi

    ft_cmd="$(trim "${line%%"${DELIMITER}"*}")"
    model_cmd="$(trim "${line#*"${DELIMITER}"}")"

    if [[ "${model_cmd}" =~ ^(ls|gls)([[:space:]]+|$) ]]; then
        model_cmd="$(trim "${model_cmd#${BASH_REMATCH[1]}}")"
    fi

    printf '%s\n%s\n' "${ft_cmd}" "${model_cmd}"
}

print_output_block() {
    local label="$1"
    local content="$2"

    printf '%b-> %s:%b\n' "${RED_THIN}" "${label}" "${RESET}"
    printf '%b--------------------------%b\n' "${RED_THIN}" "${RESET}"
    printf '%s\n' "${content}"
    printf '%b--------------------------%b\n' "${RED_THIN}" "${RESET}"
}

outputs_match() {
    local model_output="$1"
    local ft_output="$2"
    local -a model_lines=()
    local -a ft_lines=()
    local index=0

    mapfile -t model_lines < "${model_output}"
    mapfile -t ft_lines < "${ft_output}"

    if [[ "${#model_lines[@]}" -ne "${#ft_lines[@]}" ]]; then
        return 1
    fi

    while [[ "${index}" -lt "${#model_lines[@]}" ]]; do
        if [[ "${model_lines[index]}" != "${ft_lines[index]}" ]] && \
            ! [[ "${model_lines[index]}" == ls:\ * && \
                "${ft_lines[index]}" == ft_ls:\ * && \
                "${model_lines[index]#ls:}" == "${ft_lines[index]#ft_ls:}" ]] && \
            ! [[ "${model_lines[index]}" == "Try 'ls --help' for more information." && \
                "${ft_lines[index]}" == "Try 'ft_ls --help' for more information." ]]; then
            return 1
        fi
        index=$((index + 1))
    done

    return 0
}

run_test_command() {
    local command="$1"

    if [[ "${command}" == *" atime-cases/"* ]]; then
        # Reading a directory can update its atime before the second command runs.
        reset_access_time_fixture_dates || return 1
        bash -c "${command}"
        return $?
    fi

    bash -lc "${command}"
}

run_single_test() {
    local ft_args="$1"
    local model_args="$2"
    local model_cmd="${MODEL_LS_BIN} ${model_args}"
    local ft_cmd
    local ft_output="$(mktemp)"
    local model_output="$(mktemp)"
    local ft_status=0
    local model_status=0

    printf -v ft_cmd '%q' "${FT_CMD}"
    if [[ -n "${TEST_RUNNER:-}" ]]; then
        ft_cmd="${TEST_RUNNER} ${ft_cmd}"
    fi
    if [[ -n "${ft_args}" ]]; then
        ft_cmd="${ft_cmd} ${ft_args}"
    fi

    run_test_command "${ft_cmd}" >"${ft_output}" 2>&1 || ft_status=$?
    if [[ "${model_args}" == --color=* ]]; then
        LS_COLORS="${COLOR_PALETTE}" run_test_command "${model_cmd}" >"${model_output}" 2>&1 || model_status=$?
        # GNU ls emits an initial reset and wraps ordinary names in a no-op color.
        sed -E -i '0,/\x1b\[0m/s///; s/\x1b\[00m([^\x1b]*)\x1b\[0m/\1/g' "${model_output}"
    else
        run_test_command "${model_cmd}" >"${model_output}" 2>&1 || model_status=$?
    fi

    if [[ "${ft_status}" -eq "${model_status}" ]] && outputs_match "${model_output}" "${ft_output}"; then
        print_pass "ft_ls ${ft_args}"
        passed=$((passed + 1))
    else
        print_fail "ft_ls ${ft_args}"
        printf '%b-> ft_ls status: %s | ls status: %s%b\n' "${RED_THIN}" "${ft_status}" "${model_status}" "${RESET}"
        printf '%b-> model command: %s%b\n' "${RED_THIN}" "${model_cmd}" "${RESET}"

        if [[ -s "${model_output}" ]]; then
            print_output_block "ls output" "$(cat "${model_output}")"
        else
            print_info "-> ls output: <empty>"
        fi

        if [[ -s "${ft_output}" ]]; then
            print_output_block "ft_ls output" "$(cat "${ft_output}")"
        else
            print_info "-> ft_ls output: <empty>"
        fi

        if ! diff -u "${model_output}" "${ft_output}" >/dev/null 2>&1; then
            printf '%b-> diff:%b\n' "${RED_THIN}" "${RESET}"
            printf '%b--------------------------%b\n' "${RED_THIN}" "${RESET}"
            diff -u "${model_output}" "${ft_output}" || true
            printf '%b--------------------------%b\n\n' "${RED_THIN}" "${RESET}"
        fi

        failed=$((failed + 1))
    fi

    total=$((total + 1))
    rm -f "${ft_output}" "${model_output}"
}

print_recursive_listing_times() {
    local command
    local TIMEFORMAT
    printf -v TIMEFORMAT '%%3R s%b' "${RESET}"

    for command in "${MODEL_LS_BIN}" "${FT_CMD}"; do
        printf '%bExecuting %b%s -lR /%b ... ' "${YELLOW_THIN}" "${WHITE_BOLD}" "${command##*/}" "${YELLOW_THIN}"
        { time "${command}" -lR / >/dev/null 2>&1; } 2>&1
    done
}

main() {
    if [[ ! -f "${TESTS_FILE}" ]]; then
        printf '%b[ERROR] Test file not found: %s%b\n' "${RED}" "${TESTS_FILE}" "${RESET}" >&2
        exit 1
    fi

    export LANG=C
    export LC_ALL=C
    export COLUMNS=80

    mkdir -p "${SCRIPT_DIR}/testdir"
    cd "${SCRIPT_DIR}/testdir" || exit 1
    if ! prepare_test_environment; then
        remove_test_environment
        exit 1
    fi

    local line=""
    local parsed=""
    local ft_cmd=""
    local model_cmd=""

    passed=0
    failed=0
    total=0
    local skipped=0

    while IFS= read -r line || [[ -n "${line}" ]]; do
        line="$(trim "${line}")"

        if [[ -z "${line}" || "${line}" =~ ^# ]]; then
            continue
        fi

        parsed="$(parse_test_entry "${line}")" || continue
        ft_cmd="$(printf '%s\n' "${parsed}" | sed -n '1p')"
        model_cmd="$(printf '%s\n' "${parsed}" | sed -n '2p')"
        if [[ "${ft_cmd}" == *'$COLOR_CAP_FILE'* && -z "${COLOR_CAP_FILE}" ]] ||
            [[ "${ft_cmd}" == *'$COLOR_BLOCK_DEVICE'* && -z "${COLOR_BLOCK_DEVICE}" ]]; then
            printf '%b[SKIP] ft_ls %s (fixture unavailable)%b\n' "${YELLOW}" "${ft_cmd}" "${RESET}"
            skipped=$((skipped + 1))
            continue
        fi
        run_single_test "${ft_cmd}" "${model_cmd}"
    done < "${TESTS_FILE}"

    remove_test_environment

    echo
    print_recursive_listing_times
    print_summary "${total}" "${passed}" "${failed}"
    if [[ "${skipped}" -gt 0 ]]; then
        print_info "${skipped} tests skipped"
    fi

    if [[ "${failed}" -ne 0 ]]; then
        exit 1
    fi

    exit 0
}

main "$@"
