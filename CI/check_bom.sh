#!/bin/bash -ex

git grep -lI $'\xEF\xBB\xBF' -- ':(exclude)extern/' &&
    ( echo 'Files contain UTF-8 BOM. Save them as UTF-8 without BOM'; exit -1 )
exit 0
