project(
  'dwmstatus',
  'c',
  version: '1.0',
  default_options: [
    'c_std=gnu23',
    'warning_level=2',
    'optimization=2',
  ],
)

add_project_arguments(
  '-ffunction-sections',
  '-fdata-sections',
  language: 'c',
)

add_project_link_arguments(
  '-Wl,--gc-sections',
  '-Wl,-z,relro',
  '-Wl,-z,now',
  language: 'c',
)

cc = meson.get_compiler('c')

battery_name = get_option('battery')
hostname = get_option('hostname')
volume = get_option('volume')
x11 = get_option('x11')

c_args = [
  '-D_FORTIFY_SOURCE=2',
]

dependencies = [
  dependency('glib-2.0'),
]

if battery_name != ''
  c_args += '-DENABLE_BATTERY=1'
  c_args += '-DBATTERY_NAME="' + battery_name + '"'
endif

if hostname
  c_args += '-DENABLE_HOSTNAME=1'
endif

if volume
  c_args += '-DENABLE_VOLUME=1'
  dependencies += [
    dependency('wireplumber-0.5'),
    dependency('libpipewire-0.3'),
    ]
endif

if x11
  c_args += '-DENABLE_X11=1'
  dependencies += dependency('x11')
endif

sources = files(
  'src/audio.c',
  'src/battery.c',
  'src/hostname.c',
  'src/main.c',
)

executable(
  'dwmstatus',
  sources: sources,
  dependencies: dependencies,
  c_args: c_args,
  install: true,
  install_dir: get_option('prefix') / get_option('bindir'),
)
