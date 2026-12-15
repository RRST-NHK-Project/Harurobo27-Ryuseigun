cmake_minimum_required(VERSION 3.8)
project(gui_harurobo27)

find_package(ament_cmake REQUIRED)

# Web ページと launch ファイルを share/gui_harurobo27 にインストール
install(DIRECTORY launch web
  DESTINATION share/${PROJECT_NAME})

ament_package()
