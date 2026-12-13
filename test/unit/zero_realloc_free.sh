#!/bin/sh

export MALLOC_CONF="zero_realloc:free"
if [ "x${enable_fill}" = "x1" ] ; then
  export MALLOC_CONF="${MALLOC_CONF},junk:free"
fi
