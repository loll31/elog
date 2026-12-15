# Builds the documentation in mkdocs/ with MkDocs: the HTML pages in
# mkdocs/site and the whole documentation as PDF in mkdocs/site/pdf/document.pdf.
# Run by "make docs", or directly: cmake -DELOG_ROOT=<source dir> -P cmake/docs.cmake
#
# MkDocs is searched for at build time, so installing it later needs no new
# CMake configuration. It needs the Material theme and the to-pdf plugin:
#   uv tool install mkdocs --with mkdocs-material --with mkdocs-to-pdf
#   (or: pip install mkdocs mkdocs-material mkdocs-to-pdf)
# The PDF is created by WeasyPrint, which needs the Pango library
# (macOS: brew install pango, Debian: apt install libpango-1.0-0).

# Prefer the uv tool installation in ~/.local/bin over an MkDocs earlier in
# PATH (e.g. from Homebrew) which may lack the theme and the plugin
find_program(MKDOCS_EXECUTABLE NAMES mkdocs HINTS "$ENV{HOME}/.local/bin")
if (NOT MKDOCS_EXECUTABLE)
   message(FATAL_ERROR "MkDocs not found. Install it with \"uv tool install mkdocs "
                       "--with mkdocs-material --with mkdocs-to-pdf\", see cmake/docs.cmake.")
endif()

set(docs_dir "${ELOG_ROOT}/mkdocs")
message(STATUS "Building documentation in ${docs_dir}/site")

execute_process(
   COMMAND "${MKDOCS_EXECUTABLE}" build --clean -f mkdocs.yml
   WORKING_DIRECTORY "${docs_dir}"
   RESULT_VARIABLE result
)
if (NOT result STREQUAL "0")
   message(FATAL_ERROR "MkDocs documentation build failed (${result}). The to-pdf plugin "
                       "and the Pango library are needed, see cmake/docs.cmake.")
endif()
foreach (file index.html pdf/document.pdf)
   if (NOT EXISTS "${docs_dir}/site/${file}")
      message(FATAL_ERROR "MkDocs did not create ${docs_dir}/site/${file}")
   endif()
endforeach()
message(STATUS "Documentation created in ${docs_dir}/site (index.html) "
               "and ${docs_dir}/site/pdf/document.pdf")
