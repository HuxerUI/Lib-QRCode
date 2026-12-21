#include "app.h"
#include <huxerui/qrcode.h>
#include <qrcode_preview_resources.h>

#include <algorithm>
#include <array>
#include <exception>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace qrcode_demo {
using namespace huxerui;
using namespace huxerui::qrcode;

namespace {

constexpr std::array candidate_formats{
  BarcodeFormat::QRCode, BarcodeFormat::Code128, BarcodeFormat::Code39, BarcodeFormat::Code93,
  BarcodeFormat::EAN8, BarcodeFormat::EAN13, BarcodeFormat::UPCA, BarcodeFormat::UPCE,
  BarcodeFormat::ITF, BarcodeFormat::Codabar, BarcodeFormat::DataMatrix, BarcodeFormat::Aztec, BarcodeFormat::PDF417,
};

const std::vector<BarcodeFormat> writable_formats = [] {
  std::vector<BarcodeFormat> formats;
  for(auto format : candidate_formats) {
    if(CanEncode(format)) formats.push_back(format);
  }
  return formats;
}();

const std::vector<std::string> format_labels = [] {
  std::vector<std::string> labels;
  for(auto format : writable_formats) labels.emplace_back(FormatName(format));
  return labels;
}();

std::string Sample(BarcodeFormat format) {
  switch(format) {
    case BarcodeFormat::QRCode: return "https://github.com/HuxerUI";
    case BarcodeFormat::EAN8: return "96385074";
    case BarcodeFormat::EAN13: return "5901234123457";
    case BarcodeFormat::UPCA: return "012345678905";
    case BarcodeFormat::UPCE: return "01234565";
    case BarcodeFormat::ITF: return "12345678";
    case BarcodeFormat::Codabar: return "A123456B";
    case BarcodeFormat::DataMatrix:
    case BarcodeFormat::Aztec: return "HuxerUI / 二维码 / 😀";
    default: return "HUXERUI-2026";
  }
}

std::string DescribeDecode(const std::optional<DecodeResult>& result) {
  return result ? "Decoded " + std::string(FormatName(result->format)) + ": " + result->text : "No code detected.";
}

std::string DecodeReferenceImage(const RawAsset& reference) {
  // The bundled fixture is a fixed-size grayscale PGM created independently of the demo encoder.
  constexpr std::string_view header = "P5\n132 132\n255\n";
  constexpr int side = 132;
  const auto bytes = reference.ReadString(true);
  if(!bytes.starts_with(header) || bytes.size() != header.size() + side * side) {
    throw std::runtime_error("Invalid reference image.");
  }
  const auto* pixels = reinterpret_cast<const std::uint8_t*>(bytes.data() + header.size());
  return DescribeDecode(Decode({{pixels, side * side}, side, side}));
}

#ifdef QRCODE_PREVIEW_MOBILE_SMOKE
void CheckReferenceOnLaunch(const ApplicationHandle& application, const RawAsset& reference) {
  const File result_file(application.Directories().cache_directory, "qrcode-reference-result.txt");
  if(!result_file.Exists() && !result_file.WriteString(DecodeReferenceImage(reference))) {
    throw std::runtime_error("Could not write the reference image smoke result.");
  }
}
#else
void CheckReferenceOnLaunch(const ApplicationHandle&, const RawAsset&) {}
#endif

constexpr std::array pass_formats{BarcodeFormat::QRCode, BarcodeFormat::Aztec, BarcodeFormat::PDF417};

[[huxerui::composable]]
View BoardingPass(State<bool> visible) {
  constexpr auto payload = "HX218-SFO-JFK-14A";
  const auto selection = UseState(std::size_t{0});
  const auto decoded = UseState(std::string{});
  const auto symbol = Encode(payload, {.format = pass_formats[selection]});
  const auto ink = Color::Rgb(22, 37, 68);
  const auto muted = Color::Rgb(90, 107, 140);
  const bool compact = UseViewportClass() == ViewportClass::Compact;
  const auto label = [](std::string value, float size, Color color) {
    return Text(std::move(value)).Style({Font::System(size).WithWeight(FontWeight::SemiBold), color});
  };
  const auto field = [&](std::string title, std::string value) {
    return Column{label(title, 12, muted), label(value, 18, ink)}.With(Spacing(4));
  };

  View route = Row{
    Column{label("SFO", 40, ink), label("San Francisco", 13, muted)},
    Canvas([ink](PaintContext& paint, Size size) {
      const float x = size.width * 0.5F;
      for(float dx = 4; dx < x - 24; dx += 9) {
        for(float start : {dx, size.width - dx - 5})
          paint.DrawLine({start, 16}, {start + 5, 16}, Color::Rgb(161, 179, 213), {.width = 1.5F});
      }
      Path plane;
      plane.MoveTo({x - 15, 9}).LineTo({x - 12, 9}).LineTo({x - 7, 13}).LineTo({x, 13})
          .LineTo({x - 6, 1}).LineTo({x - 2, 1}).LineTo({x + 8, 13}).LineTo({x + 15, 14})
          .LineTo({x + 17, 16}).LineTo({x + 15, 18}).LineTo({x + 8, 19}).LineTo({x - 2, 31})
          .LineTo({x - 6, 31}).LineTo({x, 19}).LineTo({x - 7, 19}).LineTo({x - 12, 23})
          .LineTo({x - 15, 23}).LineTo({x - 13, 16}).Close();
      paint.FillPath(plane, ink);
    }).With(Grow(), Frame{.height = 32}),
    Column{label("JFK", 40, ink), label("New York", 13, muted)},
  }.With(CrossAlign(CrossAxisAlignment::Center), Spacing(12));
  View itinerary = Column{
    std::move(route),
    Row{field("PASSENGER", "Jamie Chen"), Spacer(), field("FLIGHT", "HX 218")},
    Row{field("BOARDING", "08:35"), Spacer(), field("GATE", "B12"), Spacer(), field("SEAT", "14A")},
  }.With(Spacing(22), Padding(24), CrossAlign(CrossAxisAlignment::Stretch));
  View code = Column{
    Barcode(symbol, {.foreground = ink}).With(Frame{.width = 264, .height = 206}),
    label(std::string(FormatName(symbol.Format())), 13, muted),
  }.With(Padding(18), CrossAlign(CrossAxisAlignment::Center));
  View body = compact ? View(Column{itinerary, Divider(), code}.With(CrossAlign(CrossAxisAlignment::Stretch)))
      : View(Row{std::move(itinerary).With(Grow()), Divider().With(Frame{.width = 1, .height = 192}), code}
          .With(CrossAlign(CrossAxisAlignment::Center)));
  View ticket = Column{
    Row{label("NORTHLINE AIR", 15, Color::White()), Spacer(), label("Boarding pass", 15, Color::White())}
        .With(Padding(EdgeInsets::Symmetric(24, 18)),
              Background(LinearGradient{.start = {0, 0}, .end = {1, 1},
                  .stops = {{0, Color::Rgb(32, 63, 186)}, {1, Color::Rgb(44, 138, 245)}}})),
    body,
  }.With(Background(Color::White()), CornerRadius(18), ClipChildren{}, CrossAlign(CrossAxisAlignment::Stretch));
  View content = Column{
    Row{label("Barcode studio", 22, ink), Spacer(), Button("Generator").OnClick([visible] { visible = false; })}
        .With(CrossAlign(CrossAxisAlignment::Center)),
    SegmentedButton({"QR Code", "Aztec", "PDF417"}, selection).OnChanged([=](std::size_t next) {
      selection = next;
      decoded = std::string{};
    }),
    ticket,
    Flow{
      Button("Decode pass").OnClick([=] {
        const auto image = symbol.Rasterize(4);
        decoded = DescribeDecode(Decode(image.View(), {.formats = {symbol.Format()}}));
      }),
      label(decoded->empty() ? "Decode the symbol to read the flight and seat." : decoded.Get(), 14,
            decoded->empty() ? muted : Color::Rgb(5, 107, 85)),
    }.With(Spacing(16), CrossAlign(CrossAxisAlignment::Center)),
  }.With(Padding(compact ? 12.0F : 26.0F), Spacing(18), CrossAlign(CrossAxisAlignment::Stretch));
  return ScrollView(content).With(ScrollBar{}, Background(Color::Rgb(235, 241, 251)));
}

} // namespace

[[huxerui::composable]]
View PreviewApp() {
  if(writable_formats.empty()) return Text("No barcode writer is enabled in this build.");
  const auto first_format = writable_formats.front();
  auto input = UseState(TextEditingValue::FromText(Sample(first_format)));
  auto format = UseState(std::size_t{0});
  auto correction = UseState(std::size_t{1});
  auto generated = UseState(Encode(Sample(first_format), {.format = first_format}));
  auto status = UseState(std::string("Ready. Edit the payload and choose Generate."));
  auto decoded_text = UseState(std::string("Choose Decode preview to inspect this symbol."));
  auto failed = UseState(false);
  auto dark = UseState(false);
  auto exporting = UseState(false);
  auto picker = UseService<FilePicker>();
  auto tasks = UseTaskScope();
  const auto application = UseApplication();
  const auto reference = UseRawResource(qrcode_preview::raw::reference_qr_pgm);
  CheckReferenceOnLaunch(application, reference);
  const auto generate = [=] {
    try {
      generated = Encode(input->text, {
        .format = writable_formats[format],
        .qr_error_correction = static_cast<ErrorCorrection>(correction.Get()),
      });
      failed = false;
      status = "Generated " + std::string(FormatName(generated->Format())) + ".";
      decoded_text = "Choose Decode preview to inspect this symbol.";
    } catch(const std::exception& error) {
      failed = true;
      status = std::string(error.what()) + " Previous preview retained.";
    }
  };
  const auto pass = UseState(false);
  static const bool can_show_pass = std::all_of(pass_formats.begin(), pass_formats.end(), [](auto type) {
    return CanEncode(type) && CanDecode(type);
  });
  if(pass && can_show_pass) return Scope([pass] { return BoardingPass(pass); });
  return MaterialTheme(dark ? MaterialDarkThemeSpec() : MaterialLightThemeSpec(), Scope([=] {
    const auto& theme = UseTheme();
    const bool compact = UseViewportClass() != ViewportClass::Expanded;
    const Symbol symbol = generated;
    const bool square = symbol.Format() == BarcodeFormat::QRCode || symbol.Format() == BarcodeFormat::DataMatrix ||
                         symbol.Format() == BarcodeFormat::Aztec;
    auto editor = Column {
      Text("Create a symbol", TextRole::Title),
      Select(format_labels, format, [](const std::string& label) { return Text(label).Key(label); })
          .Label("Format")
          .OnChanged([=](std::size_t index) {
            format = index;
            input = TextEditingValue::FromText(Sample(writable_formats[index]));
            generate();
          }).Key("format"),
      TextField(input).Label("Payload").Placeholder("Text, URL or barcode digits")
          .LineLimits(TextFieldLineLimits::MultiLine(2, 4))
          .OnChanged([=](const TextEditingValue& value) { input = value; })
          .Key("payload"),
      Text("QR error correction", TextRole::Label),
      SegmentedButton({"L", "M", "Q", "H"}, correction)
          .OnChanged([=](std::size_t index) { correction = index; })
          .With(Enabled(writable_formats[format] == BarcodeFormat::QRCode)),
      Text("Low / Medium / Quartile / High", TextRole::Label),
      Button("Generate").OnClick(generate),
      Button("Load sample").OnClick([=] {
        input = TextEditingValue::FromText(Sample(writable_formats[format]));
        generate();
      }),
      Button("Use Unicode sample").With(Enabled(writable_formats[format] == BarcodeFormat::QRCode))
          .OnClick([=] {
            input = TextEditingValue::FromText("HuxerUI / 二维码 / 日本語 / 😀");
            generate();
          }),
      Text("Keep the white quiet zone clear. Dark mode preserves black-on-white symbol contrast.", TextRole::Label),
    }.With(compact ? Frame{} : Frame{.width = 310.0F}, Padding(20.0F), Spacing(14.0F),
            CrossAlign(CrossAxisAlignment::Stretch), Background{theme.colors.surface_container_low}, CornerRadius(16.0F));
    auto preview = Column {
      Text(std::string(FormatName(symbol.Format())) + " preview", TextRole::Title),
      Barcode(symbol)
          .With(compact ? Frame{.height = square ? 240.0F : 140.0F}
                        : Frame{.width = square ? 360.0F : 560.0F, .height = square ? 360.0F : 200.0F},
                Semantics{.label = "Generated " + std::string(FormatName(symbol.Format()))})
          .Key("symbol-preview"),
      Text(std::to_string(symbol.Width()) + " × " + std::to_string(symbol.Height()) + " modules, including quiet zone",
            TextRole::Label),
      Flow {
        Button("Decode preview").OnClick([=] {
          const auto image = generated->Rasterize(4);
          decoded_text = DescribeDecode(Decode(image.View(), {.formats = {generated->Format()}}));
        }),
            Button("Decode reference image").With(Enabled(CanDecode(BarcodeFormat::QRCode))).OnClick([=] {
          try {
            decoded_text = DecodeReferenceImage(reference);
          } catch(const std::exception& error) {
            decoded_text = error.what();
          }
        }),
        Button("Export SVG").With(Enabled(!exporting && picker && picker->CanSaveFiles())).OnClick([=] {
          exporting = true;
          const auto svg = generated->ToSvg({.scale = 8});
          tasks.Launch([=]() -> Task<void> {
            try {
              const File export_file(application.Directories().temporary_directory, "huxerui-code.svg");
              if(!co_await export_file.WriteStringAsync(svg)) {
                status = "Could not prepare the SVG export.";
                failed = true;
              } else {
                const auto result = co_await picker->SaveFileAsync(export_file, {
                  .suggested_name = "huxerui-code.svg",
                  .filter = {.name = "SVG image", .extensions = {"svg"}, .content_types = {"image/svg+xml"}},
                });
                const bool saved = [](const auto& outcome) {
                  if constexpr (requires { outcome.saved; }) return outcome.saved;
                  else return outcome;
                }(result);
                status = saved ? "SVG exported." : "SVG export canceled or unavailable.";
                failed = false;
              }
            } catch(const std::exception& error) {
              status = error.what();
              failed = true;
            }
            exporting = false;
          });
        }),
      }.With(Spacing(12.0F)),
      SelectionArea { Text(decoded_text).Key("decode-result") },
      Text(status).With(Foreground(failed ? theme.colors.error : theme.colors.primary)).Key("status"),
    }.With(Padding(20.0F), Spacing(18.0F), CrossAlign(CrossAxisAlignment::Center),
            Background{theme.colors.surface}, CornerRadius(16.0F));
    View panels = compact
        ? View(Column {std::move(editor), std::move(preview)}.With(Spacing(16.0F), CrossAlign(CrossAxisAlignment::Stretch)))
        : View(Row {std::move(editor), std::move(preview).With(Grow{})}.With(Spacing(20.0F), CrossAlign(CrossAxisAlignment::Start)));
    return Column {
      Row {
        compact ? View{} : Column {
          Text("QRCode & Barcode", TextRole::Title),
          Text("Generate, inspect, decode and export symbols.", TextRole::Label),
        }.With(Grow{}, Spacing(6.0F)),
        can_show_pass ? Button("Boarding pass").OnClick([pass] { pass = true; }) : View{},
        Button(dark ? "Light theme" : "Dark theme").OnClick([=] { dark = !dark; }),
      }.With(Spacing(16.0F), CrossAlign(CrossAxisAlignment::Center)),
      ScrollView(std::move(panels)).With(Grow{}, ScrollBar{}).Key("preview-scroll"),
    }.With(Padding(compact ? 12.0F : 24.0F), Spacing(18.0F), CrossAlign(CrossAxisAlignment::Stretch),
           Background{theme.colors.background});
  }));
}

} // namespace qrcode_demo
