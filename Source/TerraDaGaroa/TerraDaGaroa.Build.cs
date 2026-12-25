// Terra da Garoa

using UnrealBuildTool;

public class TerraDaGaroa : ModuleRules
{
	public TerraDaGaroa(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Código organizado por feature, sem pastas Public/Private. Os includes
		// partem da raiz do módulo, por exemplo: #include "Camera/TDGCameraZone.h"
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG" });

		// AIModule e NavigationSystem: a criatura anda por rotas.
		// EngineSettings: usado pelo teste que confere o mapa padrão.
		// RHI: nome da GPU no log das medições de desempenho.
		// Slate e SlateCore: teclado e mouse nas telas feitas com UMG.
		PrivateDependencyModuleNames.AddRange(new string[] { "AIModule", "NavigationSystem", "EngineSettings", "RHI", "Slate", "SlateCore" });
	}
}
