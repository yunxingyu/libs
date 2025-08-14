#!/bin/bash

# shellcheck source=./ci/include.sh
source ./ci/include.sh
export LC_ALL=en_US.UTF-8

cppcheck -q --enable=all --suppress=missingIncludeSystem --inconclusive --xml --xml-version=2 ./src 2> cppcheck-result.xml
if [ $? -eq 0 ]; then
    echo "cppcheck over."
else
    echo "something wrong with cppcheck"
fi

# -Dsonar.coverageReportPaths=coverage-report.xml \     覆盖率检测
# -Dsonar.cxx.xunit.reportPaths=unittest-report.xml \   gtest检测
${SONAR_SCANNER_PATH} -X \
    -Dsonar.host.url="${SONAR_HOST_URL}" \
    -Dsonar.login="${SONAR_TOKEN}" \
    -Dsonar.projectKey="public-${CI_PROJECT_NAME}_preview" \
    -Dsonar.sources=./src \
    -Dsonar.cxx.includeDirectories=./src \
    -Dsonar.cxx.cppcheck.reportPaths=./cppcheck-result.xml \
    -Dsonar.lang.patterns.objc=- \
    -Dsonar.lang.patterns.c=- \
    -Dsonar.sourceEncoding=UTF-8 \
    -Dsonar.gitlab.only_issue_from_commit_file=true \
    -Dsonar.gitlab.comment_no_issue=true \
    -Dsonar.gitlab.project_id="$CI_PROJECT_ID" \
    -Dsonar.gitlab.commit_sha="$CI_COMMIT_SHA" \
    -Dsonar.gitlab.ref_name="$CI_COMMIT_REF_SLUG"
    # -Dsonar.qualitygate.wait=true

sonarret=$?
if [ $sonarret -eq 0 ]; then
    echo "sonarqube code-analyze-preview over."
else
    echo "sonarqube code-analyze-preview failed. ret=${sonarret}"
    mr_comment "sonar检查执行失败！详情点击$CI_JOB_URL"
    exit 1
fi