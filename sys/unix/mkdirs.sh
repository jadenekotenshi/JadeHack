#!/bin/sh
# Make each directory named, and the ones above it, where they are not there
# yet: mkdir -p for systems whose mkdir has no -p (NeXTSTEP 3.3).
#   sh mkdirs.sh DIR...
rc=0
for dir
do
    case "$dir" in
    /*) p= ;;
    *)	p=. ;;
    esac
    old=$IFS
    IFS=/
    set x $dir
    IFS=$old
    shift
    for d
    do
	test -n "$d" || continue
	p="$p/$d"
	test -d "$p" || mkdir "$p" || { rc=1 ; break ; }
    done
done
exit $rc
