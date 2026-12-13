#include <pybind11/pybind11.h>
#include "DefaultTextureLoader.h"
#include "CustomAnimationState.h"
#include "CustomSkeleton.h"

#include <spine/Atlas.h>
#include <spine/SkeletonBinary.h>
#include <spine/SkeletonJson.h>
#include <spine/SkeletonData.h>
#include <spine/AnimationStateData.h>
#include <spine/AnimationState.h>
#include <spine/Skeleton.h>
#include <pybind11/stl.h>
#include "CustomSpineReader.h"
namespace py = pybind11;
using namespace spine;
PYBIND11_MODULE(Spine380,m)
{	
	//ibo 在返回端是只读的索引，由C++端GLArray管理
	py::class_<iboBuffer>(m, "iboBuffer", py::buffer_protocol(),py::module_local())
		.def_buffer([](iboBuffer& instance)
			{
				return py::buffer_info(
					instance.ibo_data,
					sizeof(int),
					py::format_descriptor<int>::format(),
					1,
					{ instance.size },
					{ sizeof(int) }
				);
			});
	//GLArray 直接存储了vbo
	py::class_<GLArray>(m, "GLArray",py::buffer_protocol(), py::module_local())
		.def_readonly("path",&GLArray::Names)
	.def_readonly("blendRanges", &GLArray::blendRanges)//三连一组 (ibo起始, 个数, 混合模式)
		.def("getIbo",&GLArray::getIBO,py::return_value_policy::reference)
		.def_buffer([](GLArray &instance)
			{
				return py::buffer_info(
					instance.buffer,
					sizeof(float),                          
					py::format_descriptor<float>::format(),
					1,                                     
					{ instance.buffer_size },
					{ sizeof(float) }
				);
			});
	//继承GLArray 直接存储了vbo，同时还会获取本次vbo的最大范围和最小范围
	py::class_<GLArraySetUp, GLArray>(m, "GLArraySetUp", py::buffer_protocol(), py::module_local())
		.def_readonly("path", &GLArraySetUp::Names)
	.def_readonly("blendRanges", &GLArraySetUp::blendRanges)//同 GLArray：逐段混合模式
		.def("getIbo", &GLArraySetUp::getIBO, py::return_value_policy::reference)
		.def("getXSize", [](GLArraySetUp& self)
			{
				return py::make_tuple(self.minX, self.maxX);
			}, py::return_value_policy::take_ownership)
		.def("getYSize", [](GLArraySetUp& self)
			{
				return py::make_tuple(self.minY,self.maxY);
			},py::return_value_policy::take_ownership)
		.def_buffer([](GLArraySetUp& instance)
			{
				return py::buffer_info(
					instance.buffer,
					sizeof(float),
					py::format_descriptor<float>::format(),
					1,
					{ instance.buffer_size },
					{ sizeof(float) }
				);
			});

	py::class_<SkeletonData>(m, "cSkeletonData", py::module_local());
	py::class_<AnimationState>(m, "OriginalcAnimationState", py::module_local());
	py::class_<Skeleton>(m, "OriginalcSkeleton", py::module_local());



	py::class_<SpineData>(m, "SpineData", py::module_local())
		//const char* SkeletonPath
		// std::vector<std::string>& altasList
		// bool isBinary 
		// float mixTime
		.def(py::init<const char*, std::vector<std::string>&, bool,float>())

		.def("getSkeleton", &SpineData::getSkeleton
			, py::return_value_policy::reference)//生命周期由SpineData实例管理
		.def("getAnimationState", &SpineData::getAnimationState
			, py::return_value_policy::reference);//生命周期由SpineData实例管理

	py::class_<CustomSkeleton, Skeleton>(m, "cSkeleton", py::module_local())
		.def("UpdateWorldTransform", &CustomSkeleton::UpdateWorldTransform)
		.def("SetToSetupPose", &CustomSkeleton::SetToSetupPose)
		.def("SetSkin", &CustomSkeleton::SetSkin)
		.def("SetSlotsToSetupPose",&CustomSkeleton::setSlotsToSetupPose)
		.def("Update", &CustomSkeleton::Update)
		.def("SetScale", &CustomSkeleton::SetScale)
		.def("GetAnimationNames", &CustomSkeleton::GetAnimationNames,
			py::return_value_policy::copy)
		.def("GetSkinNames", &CustomSkeleton::GetSkinNames,
			py::return_value_policy::copy)
		.def("getGLBuffer", &CustomSkeleton::OriginalBuffer, py::return_value_policy::take_ownership)//生命周期由Python端管理
		.def("getInitBuffer", &CustomSkeleton::RangeBuffer, py::return_value_policy::take_ownership);//生命周期由Python端管理


	py::class_<CustomAnimationState, AnimationState>(m, "cAnimationState", py::module_local())
		.def("SetAnimation", &CustomAnimationState::SetAnimation)
		.def("SetEmptyAnimation", &CustomAnimationState::SetEmptyAnimation)
		.def("ClearTracks", &CustomAnimationState::ClearTracks)
		.def("SetAllEmptyAnimations", &CustomAnimationState::SetAllEmptyAnimations)
		.def("ClearTrack", &CustomAnimationState::ClearTrack)
		.def("Apply", &CustomAnimationState::Apply)
		.def("Update", &CustomAnimationState::Update)
		.def("SetStaticAnimation", &CustomAnimationState::SetStaticAnimation)
		.def("SetAnimationTime", &CustomAnimationState::SetStaticAnimationTime);
		
}
