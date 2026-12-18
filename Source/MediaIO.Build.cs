// Copyright Timothée Troudart. All Rights Reserved.

public class MediaIOBuild : BuildRules
{
    public MediaIOBuild(BuildEnvironment Environment) : base(Environment)
    {
        PublicDependencies.Add("Core");

        if(Environment.Platform == PlatformType.Windows)
        {
            CompilerOptions.Add("/Zc:preprocessor");

            string ThirdPartyRoot = System.Environment.GetEnvironmentVariable("MAESTRO_THIRDPARTY");

            if (string.IsNullOrEmpty(ThirdPartyRoot))
            {
                throw new Exception("Set the MAESTRO_THIRDPARTY environment variable to the folder containing libjpeg-turbo-main and libpng.");
            }

            string JpegRoot = Path.Combine(ThirdPartyRoot, "libjpeg-turbo-main");
            ThirdPartyLibrary Jpeg = new("LibJpegTurbo");
            Jpeg.IncludeDirectories.Add(Path.Combine(JpegRoot, "src"));
            Jpeg.IncludeDirectories.Add(Path.Combine(JpegRoot, "build"));
            Jpeg.Libraries.Add(Path.Combine(JpegRoot, "build", "Release", "jpeg.lib"));
            Jpeg.RuntimeFiles.Add(Path.Combine(JpegRoot, "build", "Release", "jpeg62.dll"));

            ThirdParty.Add(Jpeg);
            PrivateDependencies.Add("LibJpegTurbo");

            string PngRoot = Path.Combine(ThirdPartyRoot, "libpng");

            ThirdPartyLibrary Png = new("LibPng");
            Png.IncludeDirectories.Add(PngRoot);
            Png.IncludeDirectories.Add(Path.Combine(PngRoot, "build"));
            Png.Libraries.Add(Path.Combine(PngRoot, "build", "Release", "libpng18.lib"));
            Png.RuntimeFiles.Add(Path.Combine(PngRoot, "build", "Release", "libpng18.dll"));

            ThirdParty.Add(Png);
            PrivateDependencies.Add("LibPng");
        }
    }
}
