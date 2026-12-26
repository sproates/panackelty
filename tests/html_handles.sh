#!/bin/sh
# Standalone aggregate; pooled validation schedules these same five leaves once.
set -eu
for suite in html_handle_values html_handle_privacy html_handle_products html_recovered_preparation html_sections; do
  sh "tests/$suite.sh"
done
