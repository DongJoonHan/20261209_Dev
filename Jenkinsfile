/*
 * CI pipeline of the child lock SW (README section 9, CLAUDE.md 4.1).
 *
 * Every 10 minutes: TDD, unit, integration and system tests and the quality gate in the
 * claudecodeclang image, then the quality dashboard. Results shown in Jenkins:
 *   JUnit           test results of every level (package = level: tdd, unit, integration, system)
 *   Warnings NG     Cppcheck, Lizard (CCN <= 10, length <= 50), CLOC comment ratio, coding rules
 *   HTML Publisher  the quality dashboard (side bar link "품질 대시보드")
 *
 * Jenkins itself runs in Docker (D:/Childlock/jenkins). Each command starts a sibling container
 * through the host Docker socket with --volumes-from, so it sees the same workspace path.
 * Result: SUCCESS all targets met, UNSTABLE a target missed or a test failed, FAILURE build error.
 */

/** Runs a command in the build image inside this workspace and returns its exit code. */
def inImage(String command) {
    return sh(label: command, returnStatus: true, script: """
        docker run --rm --volumes-from "${env.JENKINS_CONTAINER}" -w "${env.WORKSPACE}" \\
          --user "\$(id -u):\$(id -g)" -e HOME=/tmp -e BRANCH_NAME -e GIT_COMMIT \\
          "${env.BUILD_IMAGE}" ${command}
    """)
}

/** One test level with run_tests.py: exit 1 test failure, 2 target missed, 3 build error. */
def runLevel(String kind, String extra = '') {
    int rc = inImage("python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py ${kind} ${extra}".trim())
    if (rc == 3) {
        error("${kind}: build or setup error (run_tests.py exit 3)")
    }
    if (rc != 0) {
        unstable("${kind}: ${rc == 1 ? 'test failure' : 'coverage or requirement target missed'} (exit ${rc})")
    }
}

pipeline {
    agent any
    triggers {
        cron('H/10 * * * *')
    }
    options {
        disableConcurrentBuilds()
        buildDiscarder(logRotator(numToKeepStr: '50', artifactNumToKeepStr: '10'))
        timeout(time: 60, unit: 'MINUTES')
    }
    environment {
        BUILD_IMAGE = 'claudecodeclang'
        JENKINS_CONTAINER = 'jenkins'
    }
    stages {
        stage('Prepare') {
            steps {
                sh 'docker image inspect "$BUILD_IMAGE" --format "build image {{.Id}}"'
                sh 'rm -rf build/*/results build/*/report build/quality build/ci build/dashboard'
            }
        }
        stage('TDD') {
            steps { script { runLevel('tdd') } }
        }
        stage('Unit') {
            steps { script { runLevel('unit') } }
        }
        stage('Integration') {
            steps { script { runLevel('integration') } }
        }
        stage('System') {
            steps {
                script {
                    // Requirement coverage on the latest sprint scope (DEC-025)
                    String scope = sh(returnStdout: true,
                        script: 'ls docs/06_sw_verification/scope_SPRINT-*.txt 2>/dev/null | sort | tail -n 1').trim()
                    runLevel('system', scope ? "--scope ${scope}" : '')
                }
            }
        }
        stage('Quality gate') {
            steps {
                script {
                    int rc = inImage('python3 .claude/skills/aspice-sw-implementation/tools/quality_gate.py')
                    if (rc > 1) {
                        error("quality gate could not run (exit ${rc})")
                    }
                    if (rc == 1) {
                        unstable('quality gate: Cppcheck, Lizard, CLOC or coding rules not met')
                    }
                }
            }
        }
        stage('Tool self-tests') {
            steps {
                script {
                    int rc = inImage('python3 -m unittest discover -s tools/dashboard') +
                             inImage('python3 -m unittest discover -s tools/ci')
                    if (rc != 0) {
                        unstable('dashboard or CI report tool tests failed')
                    }
                }
            }
        }
    }
    post {
        always {
            script {
                inImage('python3 tools/ci/ci_reports.py')
                inImage('python3 tools/dashboard/dashboard.py --out build/dashboard/ci')
            }
            junit(testResults: 'build/ci/junit/*.xml', allowEmptyResults: true)
            recordIssues(tool: cppCheck(pattern: 'build/quality/cppcheck.xml'),
                         skipBlames: true, qualityGates: [[threshold: 1, type: 'TOTAL', criticality: 'UNSTABLE']])
            recordIssues(tool: issues(id: 'lizard', name: 'Lizard', pattern: 'build/ci/issues/lizard.json'),
                         skipBlames: true, qualityGates: [[threshold: 1, type: 'TOTAL', criticality: 'UNSTABLE']])
            recordIssues(tool: issues(id: 'cloc', name: 'CLOC 주석률', pattern: 'build/ci/issues/cloc.json'),
                         skipBlames: true, qualityGates: [[threshold: 1, type: 'TOTAL', criticality: 'UNSTABLE']])
            recordIssues(tool: issues(id: 'coding-rules', name: '코딩 규칙', pattern: 'build/ci/issues/coding-rules.json'),
                         skipBlames: true, qualityGates: [[threshold: 1, type: 'TOTAL', criticality: 'UNSTABLE']])
            publishHTML(target: [reportName: '품질 대시보드', reportDir: 'build/dashboard/ci', reportFiles: 'index.html',
                                 reportTitles: '품질 대시보드', keepAll: true, alwaysLinkToLastBuild: true,
                                 allowMissing: true])
            archiveArtifacts(artifacts: 'build/*/report/summary.md, build/quality/**, build/ci/**',
                             allowEmptyArchive: true)
        }
    }
}
