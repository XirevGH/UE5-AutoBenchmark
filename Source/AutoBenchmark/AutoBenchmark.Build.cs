// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class AutoBenchmark : ModuleRules
{
	public AutoBenchmark(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput","RHI", "RenderCore"  });

		PrivateDependencyModuleNames.AddRange(new string[] {  });

		PublicIncludePathModuleNames.AddRange(new string[] { "RHI" });

		if ((Target.IsInPlatformGroup(UnrealPlatformGroup.Windows)))
		{
			PublicSystemLibraries.Add("DXGI.lib");
		}
	}
}
