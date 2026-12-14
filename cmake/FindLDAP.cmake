# Find the OpenLDAP client library
# Once done, this will define
#
# LDAP_FOUND - system has libldap
# LDAP_INCLUDE_DIRS - the ldap include directories
# LDAP_LIBRARIES - the ldap and lber libraries

if(LDAP_INCLUDE_DIRS AND LDAP_LIBRARIES)
set(LDAP_FIND_QUIETLY TRUE)
endif(LDAP_INCLUDE_DIRS AND LDAP_LIBRARIES)

# prefer plain headers to the macOS LDAP framework, whose ldap.h includes itself
set(_LDAP_SAVED_FIND_FRAMEWORK ${CMAKE_FIND_FRAMEWORK})
set(CMAKE_FIND_FRAMEWORK LAST)
find_path(LDAP_INCLUDE_DIR ldap.h)
set(CMAKE_FIND_FRAMEWORK ${_LDAP_SAVED_FIND_FRAMEWORK})

find_library(LDAP_LIBRARY ldap)
# ber_* functions used by elogd are in liblber
find_library(LBER_LIBRARY lber)

set(LDAP_INCLUDE_DIRS ${LDAP_INCLUDE_DIR})
set(LDAP_LIBRARIES ${LDAP_LIBRARY} ${LBER_LIBRARY})

# handle the QUIETLY and REQUIRED arguments and set LDAP_FOUND to TRUE if
# all listed variables are TRUE
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(LDAP DEFAULT_MSG LDAP_INCLUDE_DIR LDAP_LIBRARY LBER_LIBRARY)

mark_as_advanced(LDAP_INCLUDE_DIR LDAP_LIBRARY LBER_LIBRARY)
