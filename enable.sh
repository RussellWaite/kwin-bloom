# old way, use configure-bloom.sh now to customise all the new options
#kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key Radius 4.0
#kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key Strength 0.8
#kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key Threshold 0.1

qdbus org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect kwin_bloom

qdbus org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect kwin_bloom
