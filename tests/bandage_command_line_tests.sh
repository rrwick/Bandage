#!/usr/bin/env bash
# Run from any directory with the path to a built Bandage executable.
set -eu

if [[ $# != 1 || ! -f $1 || ! -x $1 ]]; then
    echo "Usage: $0 /path/to/Bandage" >&2
    exit 2
fi
bandage=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
fixtures=$(cd "$(dirname "$0")" && pwd)
if command -v magick >/dev/null; then
    identify_image=(magick identify)
elif command -v identify >/dev/null; then
    identify_image=(identify)
else
    echo "ImageMagick is required for the image checks" >&2
    exit 2
fi

work=$(mktemp -d "${TMPDIR:-/tmp}/bandage-cli.XXXXXXXX")
work=$(cd "$work" && pwd)
trap 'cd / && rm -rf "$work"' EXIT
cp "$fixtures/test.fastg" "$fixtures/test.csv" "$work/"
cd "$work"
passed=0
failed=0

result() {
    if [[ $1 == pass ]]; then
        echo "PASS: $2"
        passed=$((passed + 1))
    else
        echo "FAIL: $2" >&2
        failed=$((failed + 1))
    fi
}

# Error messages wrap to the terminal width, which varies between platforms.
normalise() {
    awk '{sub(/\r$/, ""); for (i=1; i<=NF; i++) {printf "%s%s", sep, $i; sep=" "}}' "$1"
}

# With no expected output, check just the exit status (help and version).
check() {
    local expected=$1 out=$2 err=$3 code=0
    shift 3
    "$bandage" "$@" >stdout 2>stderr || code=$?
    if [[ $code != "$expected" ]]; then
        result fail "$* (expected exit $expected, got $code)"
        cat stdout stderr >&2
    elif [[ $out != '*' && "$(tr -d '\r' <stdout)" != "$out" ]]; then
        result fail "$* (expected stdout '$out', got '$(cat stdout)')"
    elif [[ $err != '*' && "$(normalise stderr)" != "$err" ]]; then
        result fail "$* (expected stderr '$err', got '$(cat stderr)')"
    else
        result pass "$*"
    fi
}

expect_error() {
    local message=$1
    shift
    check 1 "" "Bandage error: $message" "$@"
}

# Recreate the sentinel for each command so one failure cannot mask another.
check_preserves_files() {
    mkdir -p bandage_temp
    cp test.csv bandage_temp/keep.csv
    check "$@"
    if cmp -s test.csv bandage_temp/keep.csv; then
        result pass "$4 preserved bandage_temp/keep.csv"
    else
        result fail "$4 changed or removed bandage_temp/keep.csv"
    fi
}

# Each invocation writes to a new file. An empty dimension can vary by layout.
image_size() {
    local filename=$1 width=$2 height=$3 size
    shift 3
    check 0 "" "" image test.fastg "$filename" "$@"
    if size=$("${identify_image[@]}" -format '%wx%h' "$filename") &&
        [[ -n $size && ( -z $width || ${size%x*} == "$width" ) &&
           ( -z $height || ${size#*x} == "$height" ) ]]; then
        result pass "$filename $size"
    else
        result fail "$filename (expected ${width:-any}x${height:-any}, got '$size')"
    fi
}

image_size default.png "" 1000
image_size default.jpg "" 1000
check 0 "" "" image test.fastg test.svg
if grep -q '<svg' test.svg; then
    result pass "SVG output"
else
    result fail "SVG output missing or invalid"
fi
image_size tall.png "" 500 --height 500
image_size short.png "" 50 --height 50
image_size wide.png 500 "" --width 500
image_size narrow.png 50 "" --width 50
image_size portrait.png 400 500 --width 400 --height 500
image_size landscape.png 500 400 --width 500 --height 400
image_size thick.png 500 400 --width 500 --height 400 --nodewidth 10000
expect_error "Value of --nodewidth must be between 0.5 and 10000 (inclusive)" image test.fastg invalid.png --nodewidth 10001

# A single horizontal node gives a taller image as its strands move apart.
printf 'S\t1\t*\tLN:i:100\n' > strands.gfa
strand_options=(--double --nodelen 1000000 --width 500)
check 0 "" "" image strands.gfa together.png "${strand_options[@]}" --doubsep 0
check 0 "" "" image strands.gfa apart.png "${strand_options[@]}" --doubsep 9.5
if together=$("${identify_image[@]}" -format '%h' together.png) &&
   apart=$("${identify_image[@]}" -format '%h' apart.png) && (( apart > together )); then
    result pass "--doubsep increases strand separation"
else
    result fail "--doubsep did not increase strand separation"
fi

# Only antialiasing adds intermediate colours to a black arrow on white.
arrow=(--width 500 --nodelen 1000000 --singlearr --colour uniform --unicolpos black --outline 0)
check 0 "" "" image strands.gfa smooth.png "${arrow[@]}"
check 0 "" "" image strands.gfa sharp.png "${arrow[@]}" --noaa
if [[ $("${identify_image[@]}" -format '%k' smooth.png) -gt 2 &&
      $("${identify_image[@]}" -format '%k' sharp.png) == 2 ]]; then
    result pass "--noaa disables antialiasing in PNG exports"
else
    result fail "unexpected colours with and without --noaa"
fi

check 0 "" "" image test.fastg transparent.png --transparent
if [[ $("${identify_image[@]}" -format '%[fx:p{0,0}.a]' default.png) == 1 &&
      $("${identify_image[@]}" -format '%[fx:p{0,0}.a]' transparent.png) == 0 ]]; then
    result pass "PNG background is opaque by default and transparent on request"
else
    result fail "unexpected PNG background alpha"
fi
check 0 "" "" image test.fastg transparent.svg --transparent
if grep -q '<rect ' test.svg && grep -q '<path ' transparent.svg && ! grep -q '<rect ' transparent.svg; then
    result pass "transparent SVG omits the background rectangle"
else
    result fail "unexpected SVG background"
fi
expect_error "--transparent requires PNG or SVG output" image test.fastg transparent.jpg --transparent

# The reason for the failed open varies by platform and locale.
for extension in png jpg svg; do
    filename="missing dir/graph.$extension"
    check 1 "" "*" image test.fastg "$filename"
    if [[ "$(tr -d '\r' <stderr)" == "Bandage error: could not save image to $filename: "?* ]] &&
        [[ $(wc -l <stderr) -eq 1 && ! -e "$filename" ]]; then
        result pass "image reports filename and reason for $extension"
    else
        result fail "expected one save error for $filename"
    fi

    # Force a short write after opening the destination, even on a writable disk.
    if [[ $OSTYPE == darwin* || $OSTYPE == linux* ]]; then
        filename="existing.$extension"
        cp test.csv "$filename"
        code=0
        (trap '' XFSZ; ulimit -f 1; "$bandage" image test.fastg "$filename") >stdout 2>stderr || code=$?
        if [[ $code == 1 && ! -s stdout ]] && grep -Fq "could not save image to $filename" stderr &&
            cmp -s test.csv "$filename"; then
            result pass "failed write preserved $filename"
        else
            result fail "expected a write error and the original $filename"
        fi
    fi
done

check 0 "*" "" image --help
if [[ $(normalise stdout) == *"--colors <file>"* ]]; then
    result pass "image help lists --colors"
else
    result fail "image help missing --colors"
fi
printf 'Node,Colour\n6,#123abc\n' > colours.csv
check 0 "" "" image test.fastg colours.svg --colors colours.csv
if grep -qi '#123abc' colours.svg; then
    result pass "SVG uses the imported node colour"
else
    result fail "SVG missing the imported node colour"
fi

# The second node is beyond the default viewport. Whole-graph exports
# must label both nodes even without an explicit --centre.
printf 'S\tA\t*\tLN:i:1000\nS\tB\t*\tLN:i:1000\nL\tA\t+\tB\t+\t0M\n' > labels.gfa
printf 'Node,Colour\nA,#345678\nB,#67890a\n' > labels.csv
check 0 "" "*" image labels.gfa labels.svg --nodelen 1000000 --width 2000 --colors labels.csv --names --textcol '#123abc'
if [[ $(grep -ic 'fill="#123abc"' labels.svg) == 2 ]]; then
    result pass "SVG includes both node labels"
else
    result fail "SVG missing node labels outside the viewport"
fi

# Info reports the entire graph. Reject settings that would silently be ignored.
expect_error "Invalid options: --scope, aroundnodes, --nodes, 1, --distance, 0" info test.fastg --tsv --scope aroundnodes --nodes 1 --distance 0
expect_error "Invalid option: --double" info test.fastg --double
expect_error "Invalid option: --tsv" info test.fastg --tsv --tsv
check 0 "*" "" info --version
check 0 "*" "" info --help
cp stdout info-help
check 0 "*" "" info --helpall
help_text=$(normalise stdout)
if cmp -s info-help stdout && [[ $help_text == *"--tsv"* && $help_text == *"Bandage reduce"* &&
                               $help_text != *"--scope"* && $help_text != *"--nodewidth"* ]]; then
    result pass "info help describes whole-graph options"
else
    result fail "info help should list --tsv and explain how to get subgraph statistics"
fi

# Check tab separators and column order as well as values. Reload a reduced graph.
check_preserves_files 0 $'test.fastg\t44\t59\t77\t77\t214441\t211053\t0\t0%\t1\t214441\t0\t35628\t78\t128\t356\t2139\t52213\t42.1417\t218160' "" info test.fastg --tsv
check_preserves_files 0 "" "" reduce test.fastg "reduced graph" --scope aroundnodes --nodes 1 --distance 0
check 0 $'reduced graph.gfa\t1\t0\t0\t0\t6070\t6070\t2\t100%\t1\t6070\t6070\t6070\t6070\t6070\t6070\t6070\t6070\t43.3433\t6070' "" info "reduced graph.gfa" --tsv

# A missing sequence is written as '*'. Its declared length determines the depth.
printf 'S\tB8go\t*\tLN:i:800\tKC:i:10000\nS\tother\tACGT\tKC:i:12\n' > missing.gfa
check 0 "" "" reduce missing.gfa subset --scope aroundnodes --nodes B8go --distance 0
check 0 $'subset.gfa\t1\t0\t0\t0\t800\t800\t2\t100%\t1\t800\t800\t800\t800\t800\t800\t800\t800\t12.5\t800' "" info subset.gfa --tsv

# A write failure must leave even an in-place reduction intact.
graph="$fixtures/test_query_paths.gfa"
queries="$fixtures/test_query_paths.fasta"
check 1 "" "*" reduce "$graph" "missing dir/out"
if grep -Fq 'missing dir/out.gfa' stderr; then
    result pass "reduce reports its output filename"
else
    result fail "missing reduce output filename"
fi
if [[ $OSTYPE == darwin* || $OSTYPE == linux* ]]; then
    cp "$graph" inplace.gfa
    code=0
    (trap '' XFSZ; ulimit -f 1; "$bandage" reduce inplace.gfa inplace.gfa) >stdout 2>stderr || code=$?
    if [[ $code == 1 && ! -s stdout ]] && grep -Fq inplace.gfa stderr && cmp -s "$graph" inplace.gfa; then
        result pass "failed in-place reduce preserved the graph"
    else
        result fail "expected a write error and the original graph"
    fi

    code=0
    (trap '' XFSZ; ulimit -f 1; "$bandage" querypaths "$graph" "$queries" limited) >stdout 2>stderr || code=$?
    if [[ $code == 1 && ! -e limited.tsv ]] && grep -Fq 'all_nodes.fasta' stderr; then
        result pass "failed database input write stopped querypaths"
    else
        result fail "expected a database input write error"
    fi
fi

# Invalid input is an error. A successful search with no matches is valid.
: > empty.fa
no_queries="Could not load queries from empty.fa: No sequences found."
check 1 "" "$no_queries" image test.fastg empty.svg --query empty.fa
check 1 "" "$no_queries" reduce test.fastg empty --query empty.fa
check 1 "*" "$no_queries" querypaths "$graph" empty.fa empty
check 1 "*" "Bandage error: could not load test.csv: Unrecognised graph format." querypaths test.csv "$queries" bad
printf '>\n' > invalid.fa
expect_error "could not load invalid.fa: Incomplete FASTA record." info invalid.fa
printf '1\t0\t31\t1\nNODE\t1\t4\t1\nACGT\n' > incomplete.LastGraph
expect_error "could not load incomplete.LastGraph: Incomplete LastGraph node record." info incomplete.LastGraph
printf '>NODE_1_length_4_cov_1;\nACGT\n>;\n' > invalid.fastg
expect_error "could not load invalid.fastg: Missing FASTG node name." info invalid.fastg
printf '\n>short\nACGT\n' > short.fa
check 0 "*" "" querypaths "$graph" short.fa short
if [[ $(wc -l <short.tsv) -eq 1 ]] && grep -Eq 'Total BLAST queries: +1' stdout; then
    result pass "one valid query with no matches"
else
    result fail "expected one query and an empty results table"
fi

check 1 "*" "*" querypaths "$graph" "$queries" "missing dir/out"
if grep -Fq 'missing dir/out.tsv' stderr && ! grep -Eq 'Results:|Saving results.*done' stdout; then
    result pass "querypaths reports failed output"
else
    result fail "expected an error instead of a success summary"
fi
check 0 "*" "" querypaths "$graph" "$queries" complete --pathfasta --hitsfasta
if grep -q 'query1_1' complete.tsv && grep -q '^>query1_1' complete_paths.fasta &&
    grep -q '^>query1_1_1' complete_hits.fasta; then
    result pass "querypaths saved all three outputs"
else
    result fail "incomplete querypaths outputs"
fi
# BLAST creates the TSV destination after the initial check. Keep it and
# roll back both optional files if publication of the table fails.
check 1 "*" "*" querypaths "$graph" "$queries" late --pathfasta --hitsfasta \
    --blastp '-export_search_strategy late.tsv'
if [[ -s late.tsv && ! -e late_paths.fasta && ! -e late_hits.fasta ]] &&
    ! grep -q 'Sequence ID' late.tsv && grep -Fq late.tsv stderr; then
    result pass "querypaths preserved a late file and rolled back both FASTAs"
else
    result fail "expected no overwrite or partial results"
fi

# BLAST needs a compatible database path even when Bandage uses a relative name.
mkdir "work dir"
cd "work dir"
TMPDIR="$PWD" check 0 "*" "" querypaths "$fixtures/test_query_paths.gfa" "$fixtures/test_query_paths.fasta" paths \
    --blastp '-export_search_strategy "search  strategy.txt"'
if [[ -s "search  strategy.txt" ]] && grep -Fq $'query1\t(9501) 1+, 4+ (500)\t1000\t' paths.tsv; then
    result pass "BLAST search from a spaced path with a quoted filename"
else
    result fail "missing BLAST strategy file or expected path"
fi
cd "$work"
check 1 "" "Unmatched double quote in BLAST parameters." reduce test.fastg invalid \
    --query "$fixtures/test_queries1.fasta" --blastp '-export_search_strategy "unfinished'

expect_error "abc.fastg does not exist" image abc.fastg test.png
expect_error "the output filename must end in .png, .jpg or .svg" image test.fastg test.abc
expect_error "could not load test.csv: Unrecognised graph format." image test.csv invalid.png
expect_error "--query must be followed by a valid filename. Could not find abc.fasta" image test.fastg test.png --query abc.fasta

# Bandage load tests
expect_error "abc.fastg does not exist" load abc.fastg
expect_error "--query must be followed by a valid filename. Could not find abc.fasta" load test.fastg --query abc.fasta

# Bandage help tests
check 0 "*" "*" --help
check 0 "*" "*" --helpall
check_preserves_files 0 "*" "*" --version

# An intervening option or flag must not make a later value look adjacent.
expect_error "--width must be followed by an integer" image test.fastg invalid.png --width --height 200 300
expect_error "--nodewidth must be followed by a number" image test.fastg invalid.png --nodewidth --nodelen 1000 20
expect_error "--nodewidth must be followed by a number" image test.fastg invalid.png --nodewidth --width 500 20
expect_error "--nodewidth must be followed by a number" image test.fastg invalid.png --nodewidth --double 20
expect_error "--nodes must be followed by a list of node names" reduce test.fastg invalid --scope aroundnodes --nodes --double
expect_error "--nodes must be followed by a list of node names" image test.fastg invalid.png --nodes --width 500 1
expect_error "--colors must be followed by a CSV filename" image test.fastg invalid.png --colors --transparent
expect_error "--blastp must be followed by blastn/tblastn parameters" reduce test.fastg invalid --blastp --double
expect_error "--nodes must be followed by a list of node names" reduce test.fastg invalid --nodes --blastp
expect_error "--nodes must be followed by a list of node names" reduce test.fastg invalid --double --nodes --double
expect_error "--nodes must be followed by a list of node names" image test.fastg invalid.png --width 500 --nodes --width
expect_error "Invalid options: --double, extra" reduce test.fastg invalid --double --nodes 1 --double extra

# Negative numbers, BLAST arguments and dash-prefixed node names remain valid.
check 0 "" "" reduce test.fastg valid --double --minlendis -10 --blastp '-word_size 12' --scope aroundnodes --nodes 1
printf 'S\t--abc\tACGT\n' > dashed.gfa
check 0 "" "" reduce dashed.gfa dashed-subset --scope aroundnodes --nodes --abc

# Bandage incorrect settings tests
expect_error "Invalid option: --abc" --abc
expect_error "--scope must be followed by entire, aroundnodes, aroundblast or depthrange" --scope
expect_error "--scope must be followed by entire, aroundnodes, aroundblast or depthrange" --scope abc
expect_error "A list of starting nodes must be given with the --nodes option when the aroundnodes scope is used." reduce test.fastg subset --scope AroundNodes
expect_error "A BLAST query must be given with the --query option when the aroundblast scope is used." reduce test.fastg subset --scope AROUNDBLAST
expect_error "A depth range must be given with the --mindepth and --maxdepth options when the depthrange scope is used." reduce test.fastg subset --scope DepthRange --mindepth 1
expect_error "A depth range must be given with the --mindepth and --maxdepth options when the depthrange scope is used." reduce test.fastg subset --scope depthrange --maxdepth 10
expect_error "--nodes must be followed by a list of node names" --nodes
expect_error "--distance must be followed by an integer" --distance
expect_error "--distance must be followed by an integer" --distance abc
expect_error "--mindepth must be followed by a number" --mindepth
expect_error "--mindepth must be followed by a number" --mindepth abc
expect_error "--mindepth must be followed by a number" reduce test.fastg subset --mindepth nan
expect_error "--maxdepth must be followed by a number" --maxdepth
expect_error "--nodelen must be followed by a number" --nodelen
expect_error "--minnodlen must be followed by a number" --minnodlen
expect_error "--edgelen must be followed by a number" --edgelen
expect_error "--edgewidth must be followed by a number" --edgewidth
expect_error "--doubsep must be followed by a number" --doubsep
expect_error "--nodseglen must be followed by a number" --nodseglen
expect_error "--iter must be followed by an integer" --iter
expect_error "--nodewidth must be followed by a number" --nodewidth
expect_error "--depwidth must be followed by a number" --depwidth
expect_error "--deppower must be followed by a number" --deppower
expect_error "--fontsize must be followed by an integer" --fontsize
expect_error "--edgecol must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --edgecol
expect_error "--edgecol must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --edgecol abc
expect_error "--outcol must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --outcol
expect_error "--outline must be followed by a number" --outline
expect_error "--selcol must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --selcol
expect_error "--textcol must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --textcol
expect_error "--toutcol must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --toutcol
expect_error "--toutline must be followed by a number" --toutline
expect_error "--colour must be followed by random, uniform, depth, blastsolid, blastrainbow or custom" --colour
expect_error "--colour must be followed by random, uniform, depth, blastsolid, blastrainbow or custom" --colour abc
expect_error "--ransatpos must be followed by an integer" --ransatpos
expect_error "--ransatneg must be followed by an integer" --ransatneg
expect_error "--ranligpos must be followed by an integer" --ranligpos
expect_error "--ranligneg must be followed by an integer" --ranligneg
expect_error "--ranopapos must be followed by an integer" --ranopapos
expect_error "--ranopaneg must be followed by an integer" --ranopaneg
expect_error "--unicolpos must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --unicolpos
expect_error "--unicolneg must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --unicolneg
expect_error "--unicolspe must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --unicolspe
expect_error "--depcollow must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --depcollow
expect_error "--depcolhi must be followed by a 6-digit hex colour (e.g. #FFB6C1), an 8-digit hex colour (e.g. #7FD2B48C) or a standard colour name (e.g. skyblue)" --depcolhi
expect_error "--depvallow must be followed by a number" --depvallow
expect_error "--depvalhi must be followed by a number" --depvalhi
expect_error "A graph must be given (e.g. via Bandage load) to use the --query option" --query
expect_error "--blastp must be followed by blastn/tblastn parameters" --blastp
expect_error "--alfilter must be followed by an integer" --alfilter
expect_error "--qcfilter must be followed by a number" --qcfilter
expect_error "--ifilter must be followed by a number" --ifilter
expect_error "--evfilter must be followed by a number in scientific notation" --evfilter
expect_error "--evfilter must be followed by a number in scientific notation" --evfilter abc
expect_error "--evfilter must be followed by a number in scientific notation" --evfilter 1
expect_error "--evfilter must be followed by a number in scientific notation" --evfilter 1.0
expect_error "--evfilter must be followed by a number in scientific notation" --evfilter e1
expect_error "--evfilter must be followed by a number in scientific notation" reduce test.fastg subset --evfilter nane-10
expect_error "--bsfilter must be followed by a number" --bsfilter
expect_error "--pathnodes must be followed by an integer" --pathnodes
expect_error "--minpatcov must be followed by a number" --minpatcov
expect_error "--minhitcov must be followed by a number" --minhitcov
expect_error '--minhitcov must be followed by a number or "off"' reduce test.fastg subset --minhitcov inf
expect_error "--minmeanid must be followed by a number" --minmeanid
expect_error "--minpatlen must be followed by a number" --minpatlen
expect_error "--maxpatlen must be followed by a number" --maxpatlen
expect_error "--minlendis must be followed by an integer" --minlendis
expect_error "--maxlendis must be followed by an integer" --maxlendis
expect_error "--maxevprod must be followed by a number in scientific notation" --maxevprod

echo "$passed passed, $failed failed"
[[ $failed == 0 ]]
