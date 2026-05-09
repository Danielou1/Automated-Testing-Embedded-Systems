#!/usr/bin/env bash
# Parse linker memory-usage tables and binary sizes into CSV + markdown.
set -euo pipefail

ARTIFACT_DIR="${1:-build/ci}"

SIZE_CSV="$ARTIFACT_DIR/binary-size.csv"
MEMORY_CSV="$ARTIFACT_DIR/memory-usage.csv"
SUMMARY_MD="$ARTIFACT_DIR/build-metrics.md"

printf 'config,artifact,size_bytes,size_limit_bytes,status\n' > "$SIZE_CSV"
printf 'config,region,used_value,used_unit,region_value,region_unit,used_percent\n' > "$MEMORY_CSV"

parse_memory_usage() {
    local config="$1"
    local log_path="$2"
    local build_label
    build_label=$(printf '%s' "$config" | tr '[:lower:]' '[:upper:]')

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
    local size_limit="${3:-}"
    local build_label
    local size_bytes
    local limit_bytes=""
    local status="recorded"

    build_label=$(printf '%s' "$config" | tr '[:lower:]' '[:upper:]')
    size_bytes=$(stat -c%s "$artifact_path")

    if [ -n "$size_limit" ]; then
        limit_bytes="$size_limit"
        if [ "$size_bytes" -le "$size_limit" ]; then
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

SIZE_LIMIT_BYTES=524288

parse_memory_usage debug   "$ARTIFACT_DIR/build-debug.log"
parse_memory_usage release "$ARTIFACT_DIR/build-release.log"

record_binary_size debug   "build/debug/weather_station.bin"
record_binary_size release "build/release/weather_station.bin" "$SIZE_LIMIT_BYTES"

write_summary
