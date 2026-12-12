# Rasterize only the short lines in this scene. The generated table is linked
# into the library so the APK and both preview targets share the same letters.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$lines=@(
  '云  鲸  航  空',
  '自动巡航中　·　捏住空中接管',
  '左右转向　前后调速　抬手上升',
  '双手捏合切换巡航与悬停',
  '捏住左侧铜杆升降，舵轮转向',
  '自动靠港中',
  '松手悬停　·　双手捏住开启巡航',
  '双手捏合，返回飞艇',
  '金穗港',
  '苍梧灯塔',
  '极光钟楼',
  '自动',
  '悬停',
  '手动',
  '启航',
  '登塔',
  '航线',
  '风向',
  '前往金穗港',
  '前往苍梧灯塔',
  '前往极光钟楼',
  '近岸限速　·　双手捏住可靠港',
  '云海边界　·　请转向或开启巡航',
  '航线已集齐　·　鲸群将在夜空相遇',
  '云下月港',
  '新航线  ·  云下月港',
  '飞往云下月港',
  '降到云层下，寻找第四座灯塔',
  '升降',
  '高度',
  '航速',
  '潜入云层，月港就在前方'
)
$w=1024
$h=96*$lines.Count
$image=[Drawing.Bitmap]::new($w,$h)
$g=[Drawing.Graphics]::FromImage($image)
$font=[Drawing.Font]::new('Microsoft YaHei',49,[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)
$title=[Drawing.Font]::new('SimSun',64,[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)
$style=[Drawing.StringFormat]::new()
$style.Alignment=$style.LineAlignment=[Drawing.StringAlignment]::Center
$g.TextRenderingHint=[Drawing.Text.TextRenderingHint]::AntiAliasGridFit
try {
    $g.Clear([Drawing.Color]::Black)
    for($i=0;$i -lt $lines.Count;$i++){
        $face=if($i -eq 0){$title}else{$font}
        $g.DrawString($lines[$i],$face,[Drawing.Brushes]::White,[Drawing.PointF]::new(512,48+96*$i),$style)
    }
    $bits=$image.LockBits([Drawing.Rectangle]::new(0,0,$w,$h),'ReadOnly','Format32bppArgb')
    $raw=[byte[]]::new(4*$w*$h)
    [Runtime.InteropServices.Marshal]::Copy($bits.Scan0,$raw,0,$raw.Length)
    $image.UnlockBits($bits)
    $list=[Collections.Generic.List[uint16]]::new()
    $run=0
    $prev=0
    for($i=0;$i -lt $raw.Length;$i+=4){
        if($prev -ne $raw[$i] -or $run -ge 255){
            $list.Add(256*$run+$prev)
            $run=0
            $prev=$raw[$i]
        }
        ++$run
    }
    $list.Add(256*$run+$prev)
    $null=New-Item -ItemType Directory -Force "$PSScriptRoot/build"
    $header="static constexpr unsigned short lettering[]={"+($list -join ',')+"};"
    [IO.File]::WriteAllText("$PSScriptRoot/build/lettering.h",$header)
} finally {
    $font.Dispose()
    $title.Dispose()
    $style.Dispose()
    $g.Dispose()
    $image.Dispose()
}
