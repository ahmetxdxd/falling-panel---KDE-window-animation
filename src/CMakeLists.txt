kcoreaddons_add_plugin(kwin6_effect_paintingdrop
    INSTALL_NAMESPACE "kwin/effects/plugins"
)

target_sources(kwin6_effect_paintingdrop PRIVATE
    main.cpp
    paintingdrop.cpp
    paintingdrop.h
)

set_property(TARGET kwin6_effect_paintingdrop APPEND PROPERTY
    AUTOMOC_MACRO_NAMES KWIN_EFFECT_FACTORY KWIN_EFFECT_FACTORY_SUPPORTED)

target_link_libraries(kwin6_effect_paintingdrop PRIVATE
    KF6::CoreAddons
    KF6::ConfigCore
    KWin::kwin
)

kcoreaddons_add_plugin(kwin_paintingdrop_config
    INSTALL_NAMESPACE "kwin/effects/configs"
)

target_sources(kwin_paintingdrop_config PRIVATE
    paintingdrop_config.cpp
    paintingdrop_config.h
)

target_link_libraries(kwin_paintingdrop_config PRIVATE
    Qt6::DBus
    Qt6::Gui
    Qt6::Widgets
    KF6::CoreAddons
    KF6::ConfigCore
    KF6::KCMUtils
)
