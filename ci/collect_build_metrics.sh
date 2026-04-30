#!/usr/bin/env bash
# Build debug + release, parse linker memory usage, check release size limit.
# Produces CSV and markdown artifacts under build/ci/.
set -euo pipefail

ARTIFACT_DIR="${1:-build/ci}"
SIZE_LIMIT_BYTES=524288

mkdir -p "$ARTIFACT_DIR"

SIZE_CSV="$ARTIFACT_DIR/binary-size.csv"
MEMORY_CSV="$ARTIFACT_DIR/memory-usage.csv"
SUMMARY_MD="$ARTIFACT_DIR/build-metrics.md"

printf 'config,artifact,size_bytes,size_limit_bytes,status\n' > "$SIZE_CSV"
printf 'config,region,used_value,used_unit,region_value,region_unit,used_percent\n' > "$MEMORY_CSV"

build_and_capture() {
    local config="$1"
    local build_label
    local log_path="$ARTIFACT_DIR/build-${config}.log"

    build_label=$(printf '%s' "$config" | tr '[:lower:]' '[:upper:]')

    scripts/build.sh "$config" 2>&1 | tee "$log_path"

    # Parse the --print-memory-usage table emitted by arm-none-eabi-ld
    awk -v config="$build_label" '
        /^Memory region[[:space:]]+Used Size[[:space:]]+Region Size[[:space:]]+%age Used$/ {
            capture = 1
            next
        }
        capture && NF == 0 {
            capture = 0
            next
        }
        capture {
            if ($1 !~ /:$/ || NF < 6) {
                capture = 0
                next
            }
            region = $1
            used_percent = $6
            gsub(":", "", region)
            gsub("%", "", used_percent)
            printf "%s,%s,%s,%s,%s,%s,%s\n", config, region, $2, $3, $4, $5, used_percent
        }
    ' "$log_path" >> "$MEMORY_CSV"

    if ! awk -F, -v config="$build_label" 'NR > 1 && $1 == config { found = 1 } END { exit(found ? 0 : 1) }' "$MEMORY_CSV"; then
        printf 'Failed to parse linker memory usage for %s build\n' "$config" >&2
        exit 1
    fi
}

record_binary_size() {
    local config="$1"
    local artifact_path="$2"
    local build_label
    local size_bytes
    local limit_bytes=""
    local status="recorded"

    build_label=$(printf '%s' "$config" | tr '[:lower:]' '[:upper:]')
    size_bytes=$(stat -c%s "$artifact_path")

    if [ "$config" = "release" ]; then
        limit_bytes="$SIZE_LIMIT_BYTES"
        if [ "$size_bytes" -le "$SIZE_LIMIT_BYTES" ]; then
            status="pass"
        else
            status="fail"
        fi
    fi

    printf '%s,%s,%s,%s,%s\n' "$build_label" "$(basename "$artifact_path")" "$size_bytes" "$limit_bytes" "$status" >> "$SIZE_CSV"
}

write_summary() {
    {
        printf '# Build Metrics\n\n'
        printf '## Binary Size\n\n'
        printf '| Build | Artifact | Size (bytes) | Limit (bytes) | Status |\n'
        printf '| --- | --- | ---: | ---: | --- |\n'
        awk -F, 'NR > 1 { printf "| %s | %s | %s | %s | %s |\n", $1, $2, $3, ($4 == "" ? "-" : $4), $5 }' "$SIZE_CSV"
        printf '\n## Memory Usage\n\n'
        printf '| Build | Region | Used | Capacity | Used %% |\n'
        printf '| --- | --- | --- | --- | ---: |\n'
        awk -F, 'NR > 1 { printf "| %s | %s | %s %s | %s %s | %s%% |\n", $1, $2, $3, $4, $5, $6, $7 }' "$MEMORY_CSV"
    } > "$SUMMARY_MD"
}

build_and_capture debug
build_and_capture release

record_binary_size debug "build/debug/weather_station.bin"
record_binary_size release "build/release/weather_station.bin"
write_summary

release_size_bytes=$(stat -c%s build/release/weather_station.bin)

if [ "$release_size_bytes" -gt "$SIZE_LIMIT_BYTES" ]; then
    printf 'Release binary exceeds limit: %s bytes > %s bytes\n' "$release_size_bytes" "$SIZE_LIMIT_BYTES" >&2
    exit 1
fi
