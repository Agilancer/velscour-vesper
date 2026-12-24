#!/bin/bash
# tools/press.sh right a =1.5 +name.png y "type jwj" ...   buttons in turn; =n waits, +file takes a picture, "type ..." types
D=$(dirname "$0")/desk.sh; for k in "$@"; do case $k in =*) sleep "${k#=}" ;; +*) "$D" shot "${k#+}" ;; *\ *) "$D" do $k >/dev/null ;; *) "$D" do press "$k" >/dev/null; sleep .12 ;; esac; done
