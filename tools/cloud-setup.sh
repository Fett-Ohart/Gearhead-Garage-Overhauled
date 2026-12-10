#!/usr/bin/env bash
# Recreate the cloud Ghidra setup (the container's /opt is wiped after about 30 days).
# Needs the two pieces of the official Ghidra zip staged from Fett's laptop
# (~/.local/share/gearhead-garage/tools/ghidra.zip.part_aa and _ab).
set -euo pipefail
DEBIAN_FRONTEND=noninteractive apt-get install -y -qq openjdk-25-jdk-headless
cat "$1" "$2" > /tmp/ghidra.zip
cd /opt && unzip -q -o /tmp/ghidra.zip && rm /tmp/ghidra.zip
echo "Run with: JAVA_HOME=/usr/lib/jvm/java-25-openjdk-amd64 /opt/ghidra_12.2_PUBLIC/support/analyzeHeadless ..."
