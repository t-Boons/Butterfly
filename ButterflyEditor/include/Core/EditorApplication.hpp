#pragma once
#include "Butterfly.hpp"

namespace Butterfly
{
	class EditorCache;
	class EditorViewport;
	class DebugRenderer;
	class GameViewport;

	class EditorApplication : public IApplicationExtention
	{
	public:
		virtual void OnInit();
		virtual void OnTick();
		virtual void OnShutdown();

		static EditorApplication& Get() { return *s_instance; }
		EditorCache& GetEditorCache() { return *m_editorCache; }
		EditorViewport& GetEditorViewport() { return *m_editorViewport; }

	private:
		inline static EditorApplication* s_instance;

		EditorCache* m_editorCache;
		EditorViewport* m_editorViewport;
		GameViewport* m_gameViewport;
	};
}