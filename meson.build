project(
    'molytho-cpp-utils',
    'cpp',
    version: '0.1',
    meson_version: '>= 1.3.0',
    default_options: ['warning_level=3', 'werror=true', 'cpp_std=c++20'],
)

boost_modules = ['regex']

dependencies = [dependency('boost', modules: boost_modules)]

sources = [
    'src/systemd_utils.cpp'
]

includes = [include_directories('include')]

lib = static_library(
    'molytho_cpp_utils',
    sources,
    install: true,
    dependencies: dependencies,
    include_directories: includes,
)

# Make this library usable as a Meson subproject.
molytho_cpp_utils_dep = declare_dependency(
    include_directories: include_directories('include'),
    dependencies: dependencies,
    link_with: lib,
)
meson.override_dependency('molytho-cpp-utils', molytho_cpp_utils_dep)
