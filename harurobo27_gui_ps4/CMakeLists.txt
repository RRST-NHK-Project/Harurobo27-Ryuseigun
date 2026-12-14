cmake_minimum_required(VERSION 3.8)
project(harurobo27_gui_ps4)

find_package(ament_cmake REQUIRED)

# Web ページと launch ファイルを share/harurobo27_gui_ps4 にインストール
install(DIRECTORY launch web
  DESTINATION share/${PROJECT_NAME})

ament_package()
