#pragma once
#include "../Graphics.h"
#include "ShadowBase.h"
#include"../../Render/LightConfig.h"
using shadowrenderFactory = std::unique_ptr<ShadowBase>;
class ShadowMapPass : public GraphicsEngine
{
public:
	explicit ShadowMapPass(OperatorAction type);
	ShadowMapPass(OperatorAction type, std::shared_ptr<Shader> shader);
	~ShadowMapPass();
	void InitBufferData() override;
	void Draw() override;
	void setRenderData(const MeshPtr& render_mesh_data,const MvpDataPtr& render_mvp_data,int instances) override;
	bool setLightState(const Lighting::LightState& state);
	bool isReady() const;
	void bindDepthTexture(GLenum textureUnit);

	void beginRenderPass() override;
	void endRenderPass() override;
	void applyShadowToShader(const std::shared_ptr<Shader> &shader, GLenum textureUnit);
private:
	ShadowBase *getActiveShadow(const Lighting::LightType& type) const;
private:
	std::map<Lighting::LightType, shadowrenderFactory> shadow_map_;
	ShadowBase* active_shadow_ = nullptr;
	GLint previous_draw_fbo_ = 0;
	GLint previous_read_fbo_ = 0;
	GLint previous_viewport_[4] = {};
	MeshPtr caster_mesh_;
	MvpDataPtr caster_mvp_data_;
	int instances_count_ = 0;
};