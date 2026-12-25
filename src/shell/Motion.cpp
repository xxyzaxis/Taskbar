#include "Shell.h"

namespace app::motion
{
	static wf::TimeSpan Span(int milliseconds, float speed)
	{
		return std::chrono::milliseconds(int(milliseconds / speed));
	}

	static wuc::CompositionEasingFunction Ease(const wuc::Compositor& compositor, int easing = 0)
	{
		if (easing == 1)
			return compositor.CreateCubicBezierEasingFunction({ .2f, 0 }, { 0, 1 });
		if (easing == 2)
			return compositor.CreateLinearEasingFunction();
		if (easing == 3)
			return compositor.CreateCubicBezierEasingFunction({ .34f, 1.56f }, { .64f, 1 });
		return compositor.CreateCubicBezierEasingFunction({ .16f, 1.f }, { .3f, 1.f });
	}

	static void Center(const wux::UIElement& element, const wuc::Visual& visual)
	{
		auto size = element.RenderSize();
		visual.CenterPoint({ size.Width / 2, size.Height / 2, 0 });
	}

	void MagnifyTo(const wux::UIElement& element, float scale, int milliseconds)
	{
		auto visual = wuxh::ElementCompositionPreview::GetElementVisual(element);
		auto compositor = visual.Compositor();
		auto size = element.RenderSize();
		visual.CenterPoint({ size.Width / 2, size.Height * .9f, 0 });

		auto animation = compositor.CreateVector3KeyFrameAnimation();
		animation.InsertKeyFrame(1, { scale, scale, 1 }, Ease(compositor));
		animation.Duration(std::chrono::milliseconds(milliseconds));
		visual.StartAnimation(L"Scale", animation);
	}

	void ScaleTo(const wux::UIElement& element, float scale, int milliseconds, float speed)
	{
		auto visual = wuxh::ElementCompositionPreview::GetElementVisual(element);
		auto compositor = visual.Compositor();
		Center(element, visual);

		auto animation = compositor.CreateVector3KeyFrameAnimation();
		animation.InsertKeyFrame(1, { scale, scale, 1 }, Ease(compositor));
		animation.Duration(Span(milliseconds, speed));
		visual.StartAnimation(L"Scale", animation);
	}

	void Enter(const wux::UIElement& element, wfn::float3 offset, float scale, int milliseconds, float faded, float speed, int easing)
	{
		wuxh::ElementCompositionPreview::SetIsTranslationEnabled(element, true);
		auto visual = wuxh::ElementCompositionPreview::GetElementVisual(element);
		auto compositor = visual.Compositor();
		auto ease = Ease(compositor, easing);
		Center(element, visual);

		auto opacity = compositor.CreateScalarKeyFrameAnimation();
		opacity.InsertKeyFrame(0, faded);
		opacity.InsertKeyFrame(1, 1, compositor.CreateLinearEasingFunction());
		opacity.Duration(Span(milliseconds / 2, speed));
		visual.StartAnimation(L"Opacity", opacity);

		auto translation = compositor.CreateVector3KeyFrameAnimation();
		translation.InsertKeyFrame(0, offset);
		translation.InsertKeyFrame(1, { 0, 0, 0 }, ease);
		translation.Duration(Span(milliseconds, speed));
		visual.StartAnimation(L"Translation", translation);

		if (scale == 1)
			return;

		auto zoom = compositor.CreateVector3KeyFrameAnimation();
		zoom.InsertKeyFrame(0, { scale, scale, 1 });
		zoom.InsertKeyFrame(1, { 1, 1, 1 }, ease);
		zoom.Duration(Span(milliseconds, speed));
		visual.StartAnimation(L"Scale", zoom);
	}

	void Rest(const wux::UIElement& element)
	{
		wuxh::ElementCompositionPreview::SetIsTranslationEnabled(element, true);
		auto visual = wuxh::ElementCompositionPreview::GetElementVisual(element);
		for (auto name : { L"Opacity", L"Translation", L"Scale" })
			visual.StopAnimation(name);
		visual.Opacity(1);
		visual.Scale({ 1, 1, 1 });
		visual.Properties().InsertVector3(L"Translation", { 0, 0, 0 });
	}

	void AttachImplicit(const wux::UIElement& element, int milliseconds, float speed)
	{
		auto compositor = wuxh::ElementCompositionPreview::GetElementVisual(element).Compositor();

		auto opacity = compositor.CreateScalarKeyFrameAnimation();
		opacity.Target(L"Opacity");
		opacity.InsertKeyFrame(0, 0);
		opacity.InsertKeyFrame(1, 1);
		opacity.Duration(Span(milliseconds, speed));

		auto show = compositor.CreateAnimationGroup();
		show.Add(opacity);
		wuxh::ElementCompositionPreview::SetImplicitShowAnimation(element, show);
	}

	void DetachImplicit(const wux::UIElement& element)
	{
		wuxh::ElementCompositionPreview::SetImplicitShowAnimation(element, nullptr);
	}
}
