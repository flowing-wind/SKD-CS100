include framework.mk

# 不会自动扫描游戏源码。新增 .cpp 时，请自己写编译规则，并将对应的 .o 加入 GAME_OBJS 参与最终链接。
GAME_OBJS := \
    $(BUILD_DIR)/obj/GameWorld/GameWorld.o \
    $(BUILD_DIR)/obj/GameWorld/LevelScreen.o \
    $(BUILD_DIR)/obj/GameWorld/Slingshot.o \
    $(BUILD_DIR)/obj/GameObject/Bird.o \
    $(BUILD_DIR)/obj/GameObject/GameObject.o \
    $(BUILD_DIR)/obj/GameObject/Obstacle.o \
    $(BUILD_DIR)/obj/GameFlow/GameSession.o

$(PROGRAM): $(FRAMEWORK_OBJS) $(GAME_OBJS) $(THIRD_PARTY_LIBS) Makefile framework.mk
	$(CXX) $(LDFLAGS) $(FRAMEWORK_OBJS) $(GAME_OBJS) $(THIRD_PARTY_LIBS) $(LDLIBS) -o $@

$(BUILD_DIR)/obj/GameWorld/%.o: src/GameWorld/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CXXFLAGS) $(PHYSICS_FP_FLAGS) -c $< -o $@

$(BUILD_DIR)/obj/GameObject/%.o: src/GameObject/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CXXFLAGS) $(PHYSICS_FP_FLAGS) -c $< -o $@

$(BUILD_DIR)/obj/GameFlow/%.o: src/GameFlow/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CXXFLAGS) $(PHYSICS_FP_FLAGS) -c $< -o $@

-include $(GAME_OBJS:.o=.d)
