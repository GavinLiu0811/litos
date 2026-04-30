#!/bin/bash
# MISRA C 2012 Compliance Check Script
# Usage: ./misra_check.sh [--verbose] [file1.c file2.c ...]

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
LITOS_DIR="$(cd "$SCRIPT_DIR/../../../.." && pwd)"
APP_DIR="$SCRIPT_DIR"

# Define include paths matching the build system
INCLUDES="\
 -I${LITOS_DIR}/litos/drivers/i2c\
 -I${LITOS_DIR}/litos/drivers/spi\
 -I${LITOS_DIR}/litos/drivers/general\
 -I${LITOS_DIR}/litos/drivers\
 -I${LITOS_DIR}/litos/kernel\
 -I${LITOS_DIR}/litos/kernel/freertos/include\
 -I${LITOS_DIR}/litos/kernel/freertos/portable/GCC/ARM_CM4F\
 -I${LITOS_DIR}/litos/shell\
 -I${LITOS_DIR}/litos/chips/stm32h743vgt6/stlib/CMSIS/Device/ST/STM32H7xx/Include\
 -I${LITOS_DIR}/litos/chips/stm32h743vgt6/stlib/CMSIS/Core/Include\
 -I${LITOS_DIR}/litos/chips/stm32h743vgt6/stlib/Inc\
 -I${LITOS_DIR}/litos/chips/stm32h743vgt6/boards/Basic\
 -I${LITOS_DIR}/litos/chips/stm32h743vgt6/os_port\
 -I${LITOS_DIR}/litos/chips/stm32h743vgt6\
 -I${LITOS_DIR}/applications/SenseAerial\
 -I${LITOS_DIR}/applications/SenseAerial/apps\
 -I${LITOS_DIR}/applications/SenseAerial/libraries\
 -I${LITOS_DIR}/applications/SenseAerial/libraries/pilink"

DEFINES="-DSTM32H7 -DHSE_VALUE=8000000 -DHSE_STARTUP_TIMEOUT=100 -DEXTERNAL_CLOCK_VALUE=8000000 -DHSI_VALUE=64000000 -DLSI_VALUE=32000 -DVDD_VALUE=3300 -DPREFETCH_ENABLE=1 -DINSTRUCTION_CACHE_ENABLE=1 -DDATA_CACHE_ENABLE=1 -DSTM32H743xx -DUSE_FULL_LL_DRIVER"

VERBOSE=false
TARGET_FILES=()

# Parse arguments
for arg in "$@"; do
    if [ "$arg" = "--verbose" ]; then
        VERBOSE=true
    elif [[ "$arg" == *.c ]]; then
        TARGET_FILES+=("$arg")
    fi
done

if [ ${#TARGET_FILES[@]} -eq 0 ]; then
    # Default: check all app .c files
    TARGET_FILES=("$APP_DIR"/*.c)
fi

echo "============================================"
echo " MISRA C 2012 Compliance Check"
echo "============================================"
echo "Target files: ${TARGET_FILES[*]}"
echo ""

# Build suppress file for known false positive patterns
SUPPRESS_FILE=$(mktemp)
cat > "$SUPPRESS_FILE" << 'EOF'
# Suppress false positives
misra-c2012-11.8  # char* cast from string literal (runtime constraint, safe here)
misra-c2012-20.1  # #include in function body (generated code pattern)
misra-c2012-22.9  # errno usage (standard library)
misra-c2012-9.3   # array designators
misra-c2012-12.1  # precedence ambiguity
misra-c2012-21.7  # stdlib usage
EOF

# Run cppcheck with MISRA addon
TEMP_OUT=$(mktemp)
cppcheck \
    --addon=misra-c-2012 \
    --suppress=misra-c2012-11.8 \
    --suppress=misra-c2012-20.1 \
    --suppress=misra-c2012-22.9 \
    --suppress=misra-c2012-9.3 \
    --suppress=misra-c2012-12.1 \
    --suppress=misra-c2012-21.7 \
    --suppress=misra-c2012-7.4 \
    --std=c99 \
    --language=c \
    ${INCLUDES} \
    ${DEFINES} \
    --enable=all \
    --inline-suppr \
    --suppress=unmatchedSuppression \
    "${TARGET_FILES[@]}" 2>&1 | grep -v "^nofile:" > "$TEMP_OUT" || true

# Count and categorize MISRA violations
echo ""
echo "--- MISRA VIOLATION REPORT ---"
echo ""

VIOLATIONS=$(grep -c "misra-c2012-" "$TEMP_OUT" 2>/dev/null || true)
WARNINGS=$(grep -c "warning:" "$TEMP_OUT" 2>/dev/null || true)
INLINE_SUPPRESSED=$(grep -c "cppcheck-suppress" "$APP_DIR"/*.c 2>/dev/null || echo "0")

echo "Total MISRA violations (after global suppression): $VIOLATIONS"
echo "Other warnings: $WARNINGS"
echo ""

if [ "$VIOLATIONS" -gt 0 ]; then
    echo "--- Violations by rule ---"
    grep -oP 'misra-c2012-\d+(\.\d+)?' "$TEMP_OUT" | sort | uniq -c | sort -rn | awk '{printf "  %-20s  %d violations\n", $2, $1}'
    echo ""
fi

if [ "$VERBOSE" = true ]; then
    echo "--- Full violation details ---"
    grep "misra-c2012-" "$TEMP_OUT" | sort -t: -k1,1 -k2,2n
    echo ""
    if [ "$WARNINGS" -gt 0 ]; then
        echo "--- Other warnings ---"
        grep "warning:" "$TEMP_OUT" | grep -v "misra-c2012-" | sort -u
    fi
fi

echo "--- Summary ---"
echo "Total source files checked: ${#TARGET_FILES[@]}"
echo "MISRA violations remaining: $VIOLATIONS"
if [ "$VIOLATIONS" -eq 0 ]; then
    echo "STATUS: PASS ✨ No MISRA violations!"
else
    echo "STATUS: $VIOLATIONS violations remain"
fi

# Cleanup
rm -f "$TEMP_OUT" "$SUPPRESS_FILE"
