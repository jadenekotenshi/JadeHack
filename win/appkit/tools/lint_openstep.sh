#!/bin/sh
# Reject language features and APIs that did not exist on OPENSTEP 4.2 (gcc 2.7.2 + the 1996 OpenStep Foundation and
# AppKit) in the AppKit port's sources.  Run from anywhere:  sh win/appkit/tools/lint_openstep.sh
# (The checks are StepHack's, which were found by building on OPENSTEP.)
cd "$(dirname "$0")/../../.." || exit 2
status=0
check() {   # description, extended-regex, files...
    desc=$1; re=$2; shift 2
    hits=$(grep -nE "$re" "$@" 2>/dev/null | grep -v '^[^:]*:[0-9]*:[[:space:]]*/\?\*' | grep -v '^[^:]*:[0-9]*:[[:space:]]*//')
    if [ -n "$hits" ]; then echo "LINT: $desc"; echo "$hits" | sed 's/^/    /'; status=1; fi
}
ROOT=$(pwd)
OBJC=$(ls win/appkit/appkit_*.m win/appkit/appkit_*.h)
CSRC="win/appkit/winappkit.c win/appkit/ak_rcfile.c win/appkit/ak_rcfile.h win/appkit/ak_schema.c win/appkit/ak_schema.h"
# check the code as OPENSTEP compiles it: the macOS-only branches are left out
T=$(mktemp -d /tmp/ostep-lint.XXXXXX) || exit 2
trap 'rm -rf "$T"' EXIT
python3 win/appkit/tools/ostep_view.py "$T" $OBJC $CSRC || exit 2
cd "$T" || exit 2

# --- language ---
check "// comments (gcc 2.7.2 -ansi rejects them in C)"     '(^|[^:"])//[^"]*$'                   $CSRC
check "@property/@synthesize/@autoreleasepool"              '@(property|synthesize|autoreleasepool|try|catch|finally)' $OBJC
check "blocks"                                              '\^[[:space:]]*\{|\^[[:space:]]*\([^)]*\)[[:space:]]*\{' $OBJC
check "dot syntax on objects / literals"                    '@\[|@\{|@[0-9(]'                     $OBJC
check "fast enumeration"                                    'for[[:space:]]*\([^;)]*[[:space:]]in[[:space:]]' $OBJC
check "Objective-C method parameter named in/out/inout/bycopy/byref/oneway (gcc 2.7.2 reads it as a type qualifier)" '^[-+][[:space:]]*\([^)]*\)[^{;]*:\([^)]*\)[[:space:]]*(in|out|inout|bycopy|byref|oneway)\b' $OBJC
check "@ before a macro (@MACRO is not an Objective-C string for gcc 2.7.2: use stringWithCString:)" '@[A-Z][A-Z_0-9]+' $OBJC
check "modern integer types (NSInteger/CGFloat/...)"        '\b(NSInteger|NSUInteger|CGFloat|CGRect|CGPoint|instancetype|nullable|__weak|__strong)\b' $OBJC
check "stdint / stdbool / inline / restrict"                '#include[[:space:]]*<(stdint|stdbool|inttypes)\.h>|\binline\b|\brestrict\b' $CSRC
check "declaration in for-init (C99)"                       'for[[:space:]]*\((int|unsigned|size_t|u8|u32)[[:space:]]+[a-z_]+[[:space:]]*=' $CSRC
check "snprintf/vsnprintf (not guaranteed on 4.2)"          '\bv?snprintf\b'                      $CSRC $OBJC

# --- APIs added after OpenStep 4.2 ---
check "NSString drawing (drawAtPoint:withAttributes:) -- use PSshow"   'drawAtPoint|drawInRect:.*withAttributes|sizeWithAttributes' $OBJC
check "NSString UTF8String (use dataUsingEncoding:)"         '\bUTF8String\b|stringWithUTF8String'  $OBJC
check "NSStream / NSURL session / GCD / performSelectorOnMainThread" 'NSStream|NSURLSession|dispatch_|performSelectorOnMainThread|NSOperation' $OBJC
check "NSSecureTextField (use SecretField)"                 'NSSecureTextField'                    $OBJC
check "stringByTrimmingCharactersInSet"                     'stringByTrimmingCharactersInSet'      $OBJC
check "NSAlert class / sheets"                              '\bNSAlert\b|beginSheet|NSSavePanel.*Sheet' $OBJC
check "NSApplicationMain"                                   'NSApplicationMain'                    $OBJC
check "-addObjectsFromArray shorthands / NSArray subscripting" '\[[a-zA-Z_]+ (objectAtIndexedSubscript|containsString|hasPrefix:)' $OBJC
check "NSLog with %ld/%lu (LP64 formats)"                   '%l[du]'                               $OBJC

check "floor/ceil/strdup in app code (implicit decl. is silently wrong for double-returning libm; strdup is not ANSI)" '\b(floor|ceil|strdup)[[:space:]]*\(' $OBJC


cd "$ROOT"
# --- Objective-C methods used before gcc 2.7.2 can know about them ---
if command -v python3 >/dev/null 2>&1; then
    python3 win/appkit/tools/check_method_order.py >/dev/null || { python3 win/appkit/tools/check_method_order.py; status=1; }
    python3 win/appkit/tools/gen_schemas.py --check || status=1
fi

if [ $status -eq 0 ]; then echo "lint: clean"; fi
exit $status
