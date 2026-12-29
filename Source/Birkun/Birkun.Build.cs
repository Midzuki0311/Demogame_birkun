// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Birkun : ModuleRules
{
	public Birkun(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"AIModule",
			"Slate",
			"SlateCore",
			"NavigationSystem",
			"AnimationCore",
			"NetCore",
			"Sockets",
			"Networking",
			"ApplicationCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Birkun",
			"Birkun/Campaign"
		});
	}
}
