#!/usr/bin/env bash
# Extract pinned sources and apply the A4.1 changes in a new catkin workspace.
set -eo pipefail
here=$(cd "$(dirname "$0")" && pwd)
ws=${1:?Usage: bash prepare.sh /path/to/new_workspace}
if [[ -e "$ws" || -L "$ws" ]]; then
    echo "Choose a new workspace. Already exists: $ws" >&2
    exit 1
fi
mkdir -- "$ws"
cd "$ws"
mkdir -p src/livox_ros_driver2 src/hik_camera_ros_driver
cache=$(mktemp -d)
trap 'rm -rf -- "$cache"' EXIT
git init -q --bare "$cache"
extract() {
    local repo=$1 revision=$2 dest=$3
    git -C "$cache" fetch -q --depth=1 "https://github.com/xiaofan4122/$repo.git" "${revision%%:*}"
    git -C "$cache" archive "$revision" | tar -xf - -C "$dest"
}
extract handheld aaa2c8f69971f648d750893a4d3aa771160b86b0:livox_ros_driver2 src/livox_ros_driver2
extract hik_camera_ros_driver b624385a242b64629555172838aa8ef3e5392637 src/hik_camera_ros_driver
(
    cd src/livox_ros_driver2
    cp package_ROS1.xml package.xml
    git apply "$here/livox-a41.patch"
)
(cd src/hik_camera_ros_driver && git apply "$here/hik-a41.patch")
echo "Prepared ROS 1 packages in $PWD/src"
