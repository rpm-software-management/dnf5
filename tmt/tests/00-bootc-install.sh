#!/usr/bin/env bash
set -exuo pipefail

if [ "$TMT_REBOOT_COUNT" -eq 0 ]; then
    BOOTC_TEMPDIR=$(mktemp -d)
    trap 'rm -rf -- "$BOOTC_TEMPDIR"' EXIT

    # Get OS info
    source /etc/os-release
    case "$ID" in
        "centos")
            BASE_IMAGE="${BASE_IMAGE:-quay.io/centos-bootc/centos-bootc:stream${VERSION_ID}}"
            ;;
        "fedora")
            BASE_IMAGE="${BASE_IMAGE:-quay.io/fedora/fedora-bootc:${VERSION_ID}}"
            ;;
    esac

    # TMT needs this key
    cp -r /root/.ssh "$BOOTC_TEMPDIR"

    # Running on Testing Farm
    if [[ -d "/var/ARTIFACTS" ]]; then
        cp -r --parents /var/ARTIFACTS "$BOOTC_TEMPDIR"
    # Running on local machine with tmt run
    else
        cp -r --parents /var/tmp/tmt "$BOOTC_TEMPDIR"
    fi

    # Some rhts-*, rstrnt-* and tmt-* commands are in /usr/local/bin
    cp -r /usr/local/bin "$BOOTC_TEMPDIR"

    # Check image building folder content
    ls -al "$BOOTC_TEMPDIR"

    pushd "$TMT_TREE/integration-tests"
        ./container-test \
        --container localhost/dnf-bot/dnf-testing-bootc:latest \
        build \
        --file ./Dockerfile.integration-tests \
        --base "$BASE_IMAGE" \
        ${PACKIT_COPR_PROJECT:+--container-arg="--env=COPR=$PACKIT_COPR_PROJECT"} \
        ${PACKIT_COPR_PROJECT:+--container-arg="--env=COPR_RPMS=$PACKIT_COPR_RPMS"}
    popd

    podman build --retry 5 --retry-delay 5s --tls-verify=false -t localhost/dnf-bot/dnf-testing-bootc-tmt:latest -f "$TMT_TREE/integration-tests/bootc/Containerfile" "$BOOTC_TEMPDIR"

    podman images
    podman run \
        --rm \
        --tls-verify=false \
        --privileged \
        --pid=host \
        -v /:/target \
        -v /dev:/dev \
        -v /var/lib/containers:/var/lib/containers \
        -v /root/.ssh:/output \
        --security-opt label=type:unconfined_t \
        localhost/dnf-bot/dnf-testing-bootc-tmt:latest \
        bootc install to-existing-root --target-transport containers-storage --acknowledge-destructive

    tmt-reboot
elif [ "$TMT_REBOOT_COUNT" -eq 1 ]; then
    # Some simple and fast checks
    bootc status
    echo "$PATH"
    printenv
    if [[ -d "/var/ARTIFACTS" ]]; then
        ls -al /var/ARTIFACTS
    else
        ls -al /var/tmp/tmt
    fi
    ls -al /usr/local/bin
    echo "Bootc system on TMT/TF runner"

    exit 0
fi
