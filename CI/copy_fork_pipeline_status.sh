#!/bin/bash

set -eou pipefail
shopt -s globstar extglob

project="$(printf '%s' "${CI_MERGE_REQUEST_SOURCE_PROJECT_PATH:-OpenMW/openmw}" | jq -sRr '@uri')"

api="${CI_API_V4_URL:-https://gitlab.com/api/v4}"
project_url="$api/projects/$project"

escaped_ref="$(printf '%s' "${CI_COMMIT_REF_NAME}" | jq -sRr '@uri')"

pipelines="$(curl --no-progress-meter --retry 3 --fail --url "$project_url/pipelines?ref=$escaped_ref&sha=$CI_COMMIT_SHA&source=push&status=success")"

if echo "$pipelines" | jq -e 'isempty(.[])' > /dev/null; then
    echo "No successful pipeline for MR source"
    exit 1
else
    echo "Found successful pipeline for MR source"
fi
