# this build script is pure slop
# i will not be bothered with the burden of learning
# cmake or bash
# hopefully this doesnt have an RCE lmfao

#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$ROOT_DIR"

ENABLE_DEBUG_UI=0
ENABLE_PROFILE=0
ENABLE_ASAN=0
ENABLE_GPU_VALIDATION=0
FRAME_WIDTH=1470.0
FRAME_HEIGHT=956.0

list_examples() {
    for source in "$ROOT_DIR"/bindings/cpp/examples/*.cpp; do
        name="$(basename "$source" .cpp)"
        if [[ $name != index ]]; then
            echo "  $name"
        fi
    done
}

usage() {
    cat <<EOF
Usage: scripts/ship.sh [--debug-ui] [--profile] [--asan] [--gpu-validation] [--frame-width N] [--frame-height N] [build|run|buildrun|debug|xcode] [example]
       scripts/ship.sh [options] [compare|library|extensions|test]

Options:
  --debug-ui  Enable the compile-time debug inspector UI
  --profile   Build with optimization, debug symbols, and frame pointers
  --asan      Build with AddressSanitizer
  --gpu-validation  Run with Metal API and shader validation enabled
  --frame-width N   Initial GUI content width (default: 512.0)
  --frame-height N  Initial GUI content height (default: 512.0)

Commands:
  build       Configure and build the application
  run         Run the existing application build
  buildrun    Configure, build, and run the application
  compare     Build and run the GUI with its synchronized browser reference
  debug       Configure and build, then run under lldb
  library     Build only the library and its GUI process
  extensions  Build only the Swift AppKit/MTK extension libraries
  xcode       Compatibility alias for build
  test        Configure, build, and run the tests

Examples (default: layout_test_scenes):
$(list_examples)
EOF
    exit 1
}

# Options may appear before or after the command and example.
POSITIONAL=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --debug-ui)
            ENABLE_DEBUG_UI=1
            shift
            ;;
        --profile)
            ENABLE_PROFILE=1
            shift
            ;;
        --asan)
            ENABLE_ASAN=1
            shift
            ;;
        --gpu-validation)
            ENABLE_GPU_VALIDATION=1
            shift
            ;;
        --frame-width)
            [[ $# -ge 2 ]] || usage
            FRAME_WIDTH="$2"
            shift 2
            ;;
        --frame-height)
            [[ $# -ge 2 ]] || usage
            FRAME_HEIGHT="$2"
            shift 2
            ;;
        --)
            shift
            POSITIONAL+=("$@")
            break
            ;;
        -*)
            usage
            ;;
        *)
            POSITIONAL+=("$1")
            shift
            ;;
    esac
done

[[ ${#POSITIONAL[@]} -eq 1 || ${#POSITIONAL[@]} -eq 2 ]] || usage
set -- "${POSITIONAL[@]}"
COMMAND="$1"
EXAMPLE="${2:-layout_test_scenes}"

if [[ $# -eq 2 ]]; then
    case "$COMMAND" in
        build|xcode|run|buildrun|debug) ;;
        *) usage ;;
    esac
fi

if [[ $EXAMPLE == index || ! -f "$ROOT_DIR/bindings/cpp/examples/$EXAMPLE.cpp" ]]; then
    echo "Unknown example: $EXAMPLE"
    echo "Available:"
    list_examples
    exit 1
fi

frame_number='^[0-9]+([.][0-9]+)?$'
[[ $FRAME_WIDTH =~ $frame_number && $FRAME_HEIGHT =~ $frame_number ]] || {
    echo "Frame width and height must be positive numbers"
    exit 1
}

if [[ $ENABLE_GPU_VALIDATION -eq 1 ]]; then
    export MTL_DEBUG_LAYER=1
    export MTL_SHADER_VALIDATION=1
fi

if [[ $ENABLE_PROFILE -eq 1 && $ENABLE_DEBUG_UI -eq 1 ]]; then
    PRESET=profile-inspector
elif [[ $ENABLE_PROFILE -eq 1 || $COMMAND == compare ]]; then
    PRESET=profile
elif [[ $ENABLE_DEBUG_UI -eq 1 ]]; then
    PRESET=inspector
else
    PRESET=release
fi

configure() {
    cmake --preset "$PRESET" -S "$ROOT_DIR" \
        -DGUI_FRAME_WIDTH="$FRAME_WIDTH" \
        -DGUI_FRAME_HEIGHT="$FRAME_HEIGHT" \
        -DGUI_ASAN="$ENABLE_ASAN"
}

build() {
    configure
    cmake --build --preset "$PRESET" --target all "$EXAMPLE"
}

binary="$ROOT_DIR/build/$PRESET/$EXAMPLE"

case "$COMMAND" in
    build|xcode)
        build
        ;;
    run)
        [[ -x "$binary" ]] || {
            echo "Missing executable: $binary"
            echo "Run: scripts/ship.sh build $EXAMPLE"
            exit 1
        }
        exec "$binary"
        ;;
    buildrun)
        build
        exec "$binary"
        ;;
    compare)
        build

        compare_url="http://localhost:3000/compare"
        web_dir="$ROOT_DIR/tests/layout/web"
        web_pid=""

        cleanup_compare() {
            if [[ -n "$web_pid" ]]; then
                kill "$web_pid" 2>/dev/null || true
                wait "$web_pid" 2>/dev/null || true
            fi
        }
        trap cleanup_compare EXIT INT TERM

        if ! curl --silent --fail "$compare_url" >/dev/null 2>&1; then
            npm --prefix "$web_dir" run dev >"$ROOT_DIR/build/$PRESET/layout-web.log" 2>&1 &
            web_pid=$!

            for _ in {1..100}; do
                if curl --silent --fail "$compare_url" >/dev/null 2>&1; then
                    break
                fi
                if ! kill -0 "$web_pid" 2>/dev/null; then
                    echo "Browser reference server failed. See build/$PRESET/layout-web.log"
                    exit 1
                fi
                sleep 0.1
            done

            if ! curl --silent --fail "$compare_url" >/dev/null 2>&1; then
                echo "Timed out waiting for $compare_url"
                exit 1
            fi
        fi

        open "$compare_url"
        "$binary"
        ;;
    debug)
        build
        exec lldb "$binary" -o run
        ;;
    library)
        configure
        cmake --build --preset "$PRESET" --target butterfly-gui
        ;;
    extensions)
        configure
        cmake --build --preset "$PRESET" --target gui_apple_extensions
        ;;
    test)
        configure
        cmake --build --preset "$PRESET" --target gui_bidi_test
        ctest --preset "$PRESET"
        ;;
    *)
        usage
        ;;
esac
