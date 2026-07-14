DepScan sample -o result/basic.d2
DepScan sample -E sample/build -E sample/external -o result/exclude_build_external.d2
DepScan sample -E sample/build -E sample/external -E !sample/external/keep -o result/exclude_build_external_keep.d2

DepScan sample/src -I sample/include -o result/import.d2
DepScan 'sample/src/*.cpp' -I sample/include -o result/import_glob_scan.d2
DepScan 'sample/src/**/*.hpp' -I sample/include -o result/import_glob_recursive_scan.d2

DepScan sample/src -I sample/include -A sample/src/main.cpp:sample/src/app,sample/include -A sample/src/legacy.c:sample/src/app -o result/allowed.d2
DepScan sample/src -A 'sample/src/*:sample/src/app' -I sample/include -o result/glob_allowed.d2

DepScan sample -E sample/build -E sample/src/nonexistent.h -I sample/include -g sample/include -g sample/external -g sample/src -o result/group.d2
DepScan sample -E sample/build -E sample/src/nonexistent.h -I sample/include -g 'sample/**/*.hpp' -o result/glob_group.d2

DepScan sample/src sample/external -I sample/include -g sample/src -g sample/external --std -o result/std.d2
DepScan sample/src -I sample/include -o result/import.json
DepScan sample/src -I sample/include --brother-links -o result/brother_links.d2
DepScan sample/src -I sample/include --group-source-header -o result/group_source_header.d2
DepScan sample/src -I sample/include --group-source-header --brother-links -o result/group_source_header_brother_links.d2

@REM Special cases:

@REM exclude unresolved path (bad practice)
DepScan sample -E sample/src/extra.hpp -o result/exclude_unresolved.d2
@REM exclude resolved path before exclude path (good practice)
DepScan sample -I sample/include -E sample/include/extra.hpp -o result/exclude_import.d2
@REM group ignored for forbidden, unresolved or unspecified modules
DepScan sample/src -g sample/src -I sample/include -A sample/src/main.cpp:sample/src -A sample/src/app:sample/src/app -A sample/src/lib:sample/src/lib -o result/ignored_group.d2

@REM exclude modules from output (--exclude-unresolved)
DepScan sample/src -I sample/include --exclude-unresolved -o result/modules_exclude_unresolved.d2

pushd result
for %%f in (*.d2) do (
    d2 "%%f" "%%~nf.png"
)
popd
