// Copyright Timothée Troudart. All Rights Reserved.

public class MediaIOProject : ProjectRules
{
    public MediaIOProject()
    {
        Description = "A lightweight C++ library to read and write images, with built-in JPEG and PNG support.";
        CppStandard = CppStandard.Cpp23;
        SupportedPlatforms.Add(PlatformType.Windows);
        ProjectReferences.Add("../Core");
    }
}
