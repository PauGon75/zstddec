project('gst-zstddec', 'c',
  version : '0.1.0',
  default_options : ['warning_level=3', 'c_std=c11'])

gst_dep = dependency('gstreamer-1.0', version : '>= 1.14')
zstd_dep = dependency('libzstd')

shared_library('gstzstddec',
  'src/gstzstddec.c',
  dependencies : [gst_dep, zstd_dep],
  install : true,
  install_dir : join_paths(get_option('libdir'), 'gstreamer-1.0'))
