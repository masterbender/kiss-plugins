#!/usr/bin/env bash
# Build the Rack Delay plugin (Release) and start its standalone app.
exec "$(dirname "${BASH_SOURCE[0]}")/_build_and_run.sh" delay RackDelay "Rack Delay"
