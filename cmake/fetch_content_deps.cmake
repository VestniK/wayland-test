include(FetchContent)
FetchContent_Declare(
  thinsys
  GIT_REPOSITORY https://github.com/VestniK/thinsys.git
  GIT_TAG 12eb216f39746d1ea6472626b0673ff3bd71a260
  OVERRIDE_FIND_PACKAGE
)

FetchContent_Declare(
  capy
  GIT_REPOSITORY https://github.com/cppalliance/capy.git
  GIT_TAG develop
  OVERRIDE_FIND_PACKAGE
)
FetchContent_Declare(
  corosio
  GIT_REPOSITORY https://github.com/cppalliance/corosio.git
  GIT_TAG develop
  OVERRIDE_FIND_PACKAGE
)
