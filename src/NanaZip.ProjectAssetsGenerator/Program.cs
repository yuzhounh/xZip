using ImageMagick;
using Mile.DotNet.Helpers;
using System.Collections.Concurrent;
using System.Xml.Linq;

namespace NanaZip.ProjectAssetsGenerator
{
    internal class Program
    {
        static string RepositoryRoot = System.IO.Path.Combine(Git.GetRootPath(), "src");

        // **************** NanaZip Modification Start ****************
        // Palette PNG inputs must not produce legacy AND/XOR icons: transparent
        // pixels with residual RGB otherwise invert the window background.
        static void GenerateAlphaIconFile(
            IReadOnlyDictionary<int, MagickImage> IconSources, string OutputPath)
        {
            using var Icons = new MagickImageCollection();
            foreach (int Size in ImageAssets.IconSizes)
            {
                Icons.Add(new MagickImage(IconSources[Size]));
                var Frame = Icons[Icons.Count - 1];
                Frame.Alpha(AlphaAction.Set);
                Frame.ColorType = ColorType.TrueColorAlpha;
                Frame.Depth = 8;
                using var Pixels = Frame.GetPixels();
                var Alpha = Pixels.GetChannelIndex(PixelChannel.Alpha)
                    ?? throw new InvalidOperationException("ICO frame has no alpha channel.");
                var Red = Pixels.GetChannelIndex(PixelChannel.Red)
                    ?? throw new InvalidOperationException("ICO frame has no red channel.");
                var Green = Pixels.GetChannelIndex(PixelChannel.Green)
                    ?? throw new InvalidOperationException("ICO frame has no green channel.");
                var Blue = Pixels.GetChannelIndex(PixelChannel.Blue)
                    ?? throw new InvalidOperationException("ICO frame has no blue channel.");
                for (int Y = 0; Y < Size; ++Y)
                    for (int X = 0; X < Size; ++X)
                    {
                        var Pixel = Pixels.GetPixel(X, Y);
                        if (Pixel.GetChannel(Alpha) == 0)
                        {
                            Pixel.SetChannel(Red, 0);
                            Pixel.SetChannel(Green, 0);
                            Pixel.SetChannel(Blue, 0);
                        }
                    }
            }
            Icons.Write(OutputPath);
        }
        // **************** NanaZip Modification End ****************

        static void Main(string[] args)
        {
            bool Custom = args.Contains("--custom");
            if (Custom)
            {
                string SourcePath = RepositoryRoot + @"\Assets\OriginalAssets\NanaZip\Standard\Standard.svg";
                using MagickImage Source = new MagickImage(SourcePath,
                    new MagickReadSettings { BackgroundColor = MagickColors.Transparent });
                foreach (int Size in ImageAssets.AssetSizes)
                {
                    using var Image = Source.Clone();
                    Image.Resize((uint)Size, (uint)Size);
                    Image.Write(RepositoryRoot + $@"\Assets\OriginalAssets\NanaZip\Standard\Standard_{Size}.png");
                    Image.Write(RepositoryRoot + $@"\Assets\OriginalAssetsOptimized\NanaZip\Standard\Standard_{Size}.png");
                }
                // **************** NanaZip Modification Start ****************
                // Application and file associations share one logo source.
                string ArchivePath = RepositoryRoot + @"\Assets\OriginalAssets\NanaZip\ArchiveFile";
                File.Copy(SourcePath, ArchivePath + @"\ArchiveFile.svg", true);
                using (MagickImage Archive = new MagickImage(ArchivePath + @"\ArchiveFile.svg",
                    new MagickReadSettings { BackgroundColor = MagickColors.Transparent }))
                {
                    foreach (int Size in ImageAssets.AssetSizes)
                    {
                        using var Image = Archive.Clone();
                        Image.Resize((uint)Size, (uint)Size);
                        Image.Write(ArchivePath + $@"\ArchiveFile_{Size}.png");
                    }
                }
                // **************** NanaZip Modification End ****************
                foreach (string Variant in new[] { "ContrastBlack", "ContrastWhite" })
                {
                    XDocument Svg = XDocument.Load(SourcePath);
                    string Body = Variant == "ContrastBlack" ? "white" : "black";
                    string Detail = Variant == "ContrastBlack" ? "black" : "white";
                    foreach (XElement Element in Svg.Descendants())
                    {
                        Element.Attribute("filter")?.Remove();
                        Element.Attribute("fill-opacity")?.Remove();
                        XAttribute? Fill = Element.Attribute("fill");
                        if (Fill != null && Fill.Value != "none")
                            Fill.Value = Element.Ancestors().Any(e => e.Name.LocalName == "mask")
                                ? "white" : (Fill.Value == "white" ? Detail : Body);
                    }
                    Svg.Root?.Elements().FirstOrDefault(e => e.Name.LocalName == "defs")?.Remove();
                    string VariantPath = RepositoryRoot + $@"\Assets\OriginalAssets\NanaZip\{Variant}\{Variant}.svg";
                    Svg.Save(VariantPath);
                    using MagickImage Contrast = new MagickImage(VariantPath,
                        new MagickReadSettings { BackgroundColor = MagickColors.Transparent });
                    foreach (int Size in ImageAssets.AssetSizes)
                    {
                        using var Image = Contrast.Clone();
                        Image.Resize((uint)Size, (uint)Size);
                        Image.Write(RepositoryRoot + $@"\Assets\OriginalAssets\NanaZip\{Variant}\{Variant}_{Size}.png");
                    }
                }
            }
            {
                string SourcePath = RepositoryRoot + @"\Assets\OriginalAssets\NanaZip";

                string OutputPath = RepositoryRoot + @"\Assets\PackageAssets";

                ConcurrentDictionary<int, MagickImage> StandardSources =
                    new ConcurrentDictionary<int, MagickImage>();
                ConcurrentDictionary<int, MagickImage> StandardIconSources =
                    new ConcurrentDictionary<int, MagickImage>();
                ConcurrentDictionary<int, MagickImage> ContrastBlackSources =
                    new ConcurrentDictionary<int, MagickImage>();
                ConcurrentDictionary<int, MagickImage> ContrastWhiteSources =
                    new ConcurrentDictionary<int, MagickImage>();

                ConcurrentDictionary<int, MagickImage> ArchiveFileSources =
                    new ConcurrentDictionary<int, MagickImage>();

                ConcurrentDictionary<int, MagickImage> SfxStubSources =
                    new ConcurrentDictionary<int, MagickImage>();

                foreach (var AssetSize in ImageAssets.AssetSizes)
                {
                    StandardSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath,
                        "Standard",
                        AssetSize));
                    StandardIconSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath.Replace("OriginalAssets", "OriginalAssetsOptimized"),
                        "Standard",
                        AssetSize));
                    ContrastBlackSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath,
                        "ContrastBlack",
                        AssetSize));
                    ContrastWhiteSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath,
                        "ContrastWhite",
                        AssetSize));

                    ArchiveFileSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath,
                        "ArchiveFile",
                        AssetSize));

                    SfxStubSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath.Replace("OriginalAssets", "OriginalAssetsOptimized"),
                        "SelfExtractingExecutable",
                        AssetSize));
                }

                ImageAssets.GeneratePackageApplicationImageAssets(
                    StandardSources,
                    ContrastBlackSources,
                    ContrastWhiteSources,
                    OutputPath);

                ImageAssets.GeneratePackageFileAssociationImageAssets(
                    ArchiveFileSources,
                    OutputPath,
                    @"ArchiveFile");

                // **************** NanaZip Modification Start ****************
                if (Custom)
                    GenerateAlphaIconFile(StandardIconSources, OutputPath + @"\..\NanaZip.ico");
                else
                    ImageAssets.GenerateIconFile(StandardIconSources, OutputPath + @"\..\NanaZip.ico");
                // **************** NanaZip Modification End ****************

                ImageAssets.GenerateIconFile(
                    SfxStubSources,
                    OutputPath + @"\..\NanaZipSfx.ico");

                StandardSources[64].Write(
                    OutputPath + @"\..\NanaZip.png");
            }

            if (!Custom)
            {
                string SourcePath = RepositoryRoot + @"\Assets\OriginalAssets\NanaZipPreview";

                string OutputPath = RepositoryRoot + @"\Assets\PreviewPackageAssets";

                ConcurrentDictionary<int, MagickImage> StandardSources =
                    new ConcurrentDictionary<int, MagickImage>();
                ConcurrentDictionary<int, MagickImage> StandardIconSources =
                    new ConcurrentDictionary<int, MagickImage>();
                ConcurrentDictionary<int, MagickImage> ContrastBlackSources =
                    new ConcurrentDictionary<int, MagickImage>();
                ConcurrentDictionary<int, MagickImage> ContrastWhiteSources =
                    new ConcurrentDictionary<int, MagickImage>();

                ConcurrentDictionary<int, MagickImage> ArchiveFileSources =
                    new ConcurrentDictionary<int, MagickImage>();

                ConcurrentDictionary<int, MagickImage> SfxStubSources =
                    new ConcurrentDictionary<int, MagickImage>();

                foreach (var AssetSize in ImageAssets.AssetSizes)
                {
                    StandardSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath,
                        "Standard",
                        AssetSize));
                    StandardIconSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath.Replace("OriginalAssets", "OriginalAssetsOptimized"),
                        "Standard",
                        AssetSize));
                    ContrastBlackSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath,
                        "ContrastBlack",
                        AssetSize));
                    ContrastWhiteSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath,
                        "ContrastWhite",
                        AssetSize));

                    ArchiveFileSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath,
                        "ArchiveFile",
                        AssetSize));

                    SfxStubSources[AssetSize] = new MagickImage(string.Format(
                        @"{0}\{1}\{1}_{2}.png",
                        SourcePath.Replace("OriginalAssets", "OriginalAssetsOptimized"),
                        "SelfExtractingExecutable",
                        AssetSize));
                }

                ImageAssets.GeneratePackageApplicationImageAssets(
                    StandardSources,
                    ContrastBlackSources,
                    ContrastWhiteSources,
                    OutputPath);

                ImageAssets.GeneratePackageFileAssociationImageAssets(
                    ArchiveFileSources,
                    OutputPath,
                    @"ArchiveFile");

                ImageAssets.GenerateIconFile(
                    StandardIconSources,
                    OutputPath + @"\..\NanaZipPreview.ico");

                ImageAssets.GenerateIconFile(
                    SfxStubSources,
                    OutputPath + @"\..\NanaZipPreviewSfx.ico");

                StandardSources[64].Write(
                    OutputPath + @"\..\NanaZipPreview.png");
            }

            Console.WriteLine(
                "NanaZip.ProjectAssetsGenerator task has been completed.");
            if (!Console.IsInputRedirected && !Custom)
                Console.ReadKey();
        }
    }
}
