#!/bin/bash
# Publish firmware to M5Burner for all device targets.
set -e

VERSION="${1:?Usage: $0 <version>}"
TEMPLATE_DIR="m5burner"
DESCRIPTION_FILE="$TEMPLATE_DIR/description.txt"
M5_BURNER_CLI_VERSION="${M5_BURNER_CLI_VERSION:-1.0.0}"

echo "Publishing firmware v$VERSION to M5Burner..."
echo ""

FAILED=0

for TEMPLATE in "$TEMPLATE_DIR"/*.json; do
    KEY=$(basename "$TEMPLATE" .json)
    PAYLOAD="$TEMPLATE_DIR/payload_${KEY}.json"

    echo "--- $KEY ---"

    # Fill the manifest template with the release version and description.
    jq --arg version "$VERSION" --rawfile desc "$DESCRIPTION_FILE" '
        .versionName = $version
        | .versionDescription = $desc
        | .binFile = (.binFile | sub("__VERSION__"; $version))
    ' "$TEMPLATE" > "$PAYLOAD"

    if ! npx -y "m5-burner-cli@$M5_BURNER_CLI_VERSION" firmware upload "$PAYLOAD"; then
        echo "WARNING: failed to publish $KEY, continuing..."
        FAILED=1
    fi

    rm -f "$PAYLOAD"
    echo ""
done

if [ "$FAILED" -ne 0 ]; then
    echo "::error::One or more devices failed to publish to M5Burner"
    exit 1
fi

echo "All devices published successfully!"
