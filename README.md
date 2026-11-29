## 开发环境： VS Studio 2022 、Qt6.10、 C++20  

- Windows 下构建会将 Qt 运行库部署到构建输出目录，并将中文翻译生成到 `build/translations`；请运行 `build/OpenglEngine.exe`。

- 架构分层说明文档：`Doc/架构分层设计说明.md`

- 在场景树或视口中选中模型后，可拖动属性面板的 XYZ 滑块实时调整位置、旋转和缩放。滑块精度：位置 0.001（默认范围 ±5），旋转 0.01 度（XYZ 欧拉角 `Rx * Ry * Rz`，范围 ±180），缩放 0.001（默认范围 0.01～5，最小值 0.01）；超出默认范围的值会自动扩展滑块范围。滑块右侧的数值框可直接输入精确值，或用滚轮/方向键微调（位置、缩放步长 0.01，旋转步长 0.1 度）。切换模型及鼠标拖动会同步回显，点击空白处取消选择后禁用滑块。灯光仍使用专用灯光编辑面板。
- 视口默认采用类似 Blender “用户透视”的斜上方俯视视角（地平线位于画面上部），背景为中性灰；地板向远处延伸并按距离雾化到背景色，不再露出地板边缘。新建模型不再带初始倾斜。视口中移动模型时，模型在穿过自身、平行于屏幕的平面上跟随鼠标（同 Blender 的 G 键）。

- __开发问题：在初始化 带有initializeOpenGLFunctions(); 的类的时候， 要在QOpenGLWidget 自定义类构造之后初始化。__

- __生成翻译文件:__

  ```cpp	
  # 生成 以及更新ts qm 文件
  qt_add_translations(OpenglEngine
      TS_FILES 
          translations/zh_CN.ts
          translations/en_US.ts
  )
  # 需要更新 TS 翻译源文件时，手动构建 update_translations 目标；普通构建不会改写 TS 文件
  ```


- __指定路径生成ui_*.h:___

  __qt_wrap_ui(UI_HEADERS  ${UI_FILES} ) 强制生成ui_h 文件，默认生成在自定义buildRoot 路径， target_include_directories(OpenglEngine PRIVATE ${CMAKE_CURRENT_BINARY_DIR}) 要将ui_*h目录包括进来__

  ```cpp
   qt_wrap_ui(OpenglEngine UI_HEADERS  ${UI_FILES} )
   target_include_directories(OpenglEngine PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
  ```

  

- __vs studio 设置生成命令行终端 便于log 调试：__

  ```cpp
  set_target_properties(${PROJECT_NAME}
      PROPERTIES
          WIN32_EXECUTABLE false
  )
   WIN32_EXECUTABLE true //则是隐藏
  
  ```

  
