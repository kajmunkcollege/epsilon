$(call depends_on_transparent_themed_image,apps,$(PATH_apps)/converter/app.cpp,$(PATH_apps)/icons/light/converter_light_icon.png,$(PATH_apps)/icons/dark/converter_dark_icon.png,:-test)

SOURCES_apps += $(addprefix $(PATH_apps)/converter/,$(addsuffix :-test, \
  app.cpp \
  converter_controller.cpp \
))

$(call i18n_without_universal,converter/i18n/base)
