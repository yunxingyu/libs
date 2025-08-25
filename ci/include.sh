#!/bin/bash

function echo_and_exit() {
    echo "$*"
    exit 1
}

function mr_comment() {
    comment="本次commit:$CI_COMMIT_SHORT_SHA $1"
    curl --request POST --header "PRIVATE-TOKEN: $DANGER_GITLAB_API_TOKEN" \
        --data-urlencode "body=${comment}" \
        --url "http://ls.ldrobot.com/api/v4/projects/$CI_PROJECT_ID/merge_requests/$CI_MERGE_REQUEST_IID/notes"
}
