$ErrorActionPreference='Stop'
$out='D:\QNX\work\greenhouse_uwb_sil\deliverables\Greenhouse_UWB_QNX_SIL.pptx'
function C($hex){[System.Drawing.ColorTranslator]::ToOle([System.Drawing.ColorTranslator]::FromHtml('#'+$hex))}
function Txt($s,$x,$y,$w,$h,$text,$size=18,$color='24342A',$bold=$false,$align=1){
 $sh=$s.Shapes.AddTextbox(1,$x,$y,$w,$h);$sh.TextFrame.MarginLeft=0;$sh.TextFrame.MarginRight=0;$sh.TextFrame.MarginTop=0;$sh.TextFrame.MarginBottom=0;$sh.TextFrame.WordWrap=-1;$r=$sh.TextFrame.TextRange;$r.Text=$text.Replace('\n',[Environment]::NewLine);$r.Font.Name='Calibri';$r.Font.Size=$size;$r.Font.Bold=$bold;$r.Font.Color.RGB=(C $color);$r.ParagraphFormat.Alignment=$align
}
function Box($s,$x,$y,$w,$h,$fill,$line=$fill,$radius=5){$sh=$s.Shapes.AddShape($radius,$x,$y,$w,$h);$sh.Fill.ForeColor.RGB=(C $fill);$sh.Line.ForeColor.RGB=(C $line)}
function Line($s,$x1,$y1,$x2,$y2,$color='47684E',$weight=2){$l=$s.Shapes.AddConnector(1,$x1,$y1,$x2,$y2);$l.Line.ForeColor.RGB=(C $color);$l.Line.Weight=$weight;$l.Line.EndArrowheadStyle=3}
function Base($pres,$title,$num,$dark=$false){$s=$pres.Slides.Add($pres.Slides.Count+1,12);$s.FollowMasterBackground=0;if($dark){$s.Background.Fill.ForeColor.RGB=(C '1F3D28')}else{$s.Background.Fill.ForeColor.RGB=(C 'F5F7F2');Box $s 42 34 18 18 '6B9B57' '6B9B57' 9;Txt $s 76 32 840 40 $title 25 '213B2B' $true};if(!$dark){Txt $s 42 510 800 18 'GREENHOUSE UWB • QNX SIL • GROUP REVIEW DRAFT' 9 '718074' $false};Txt $s 890 510 28 18 "$num" 9 '718074' $false 3;return $s}
$app=New-Object -ComObject PowerPoint.Application;$app.Visible=$true;$pres=$app.Presentations.Add();$pres.PageSetup.SlideWidth=960;$pres.PageSetup.SlideHeight=540
# 1 cover
$s=Base $pres '' '01' $true
Box $s 0 0 960 540 '1F3D28' '1F3D28' 1
Box $s 670 100 200 200 '31583A' '31583A' 9;Box $s 750 230 130 130 '6B9B57' '6B9B57' 9;Box $s 640 305 100 100 '97BC62' '97BC62' 9
Txt $s 62 70 540 30 'SCSE 3143  |  UBIQUITOUS COMPUTING' 14 'B9D5A4' $true
Txt $s 62 140 580 115 'Greenhouse Robot\nPositioning' 40 'FFFFFF' $true
Txt $s 64 268 560 65 'UWB-based QNX Neutrino 8.0\nSoftware-in-the-Loop prototype' 21 'E2EBDD' $false
Txt $s 64 386 520 48 'SDG 2 • ZERO HUNGER\nGroup presentation draft • names to be added' 13 'B9D5A4' $true
# 2 application
$s=Base $pres 'Real application: greenhouse robot localization' '02'
Txt $s 54 100 380 84 'Four fixed UWB anchors locate a tag carried by a crop-protection robot.' 22 '213B2B' $true
Txt $s 54 206 375 110 'Published study: Li et al. (2024), Agriculture 14(9), 1479. Greenhouse plants and structures create NLOS ranging errors.' 16 '405547'
Txt $s 54 355 380 82 'Paper result: dynamic RMSE 0.416 m → 0.134 m using its IUKF method.' 17 '31583A' $true
# greenhouse graphic
Box $s 510 112 365 260 'EAF1E5' '6B9B57' 1
Line $s 545 340 685 155 '6B9B57' 2;Line $s 820 340 685 155 '6B9B57' 2
foreach($xy in @(@(545,330),@(815,330),@(545,135),@(815,135))){Box $s $xy[0] $xy[1] 24 24 '31583A' '31583A' 9}
Box $s 660 236 50 36 'D77955' 'D77955' 5;Txt $s 616 287 140 25 'robot + UWB tag' 12 '213B2B' $true 2
Txt $s 552 390 300 32 'Anchor geometry • tag ranges • estimated position' 13 '405547' $false 2
# 3 architecture
$s=Base $pres 'QNX SIL architecture: four processes' '03'
$labels=@(@('Sensor node','100 ms range frames'),@('IPC / security broker','validate + estimate'),@('Actuator control','watchdog + safe state'),@('Telemetry client','JSON log'))
$xs=@(56,284,526,746);for($i=0;$i -lt 4;$i++){Box $s $xs[$i] 190 166 112 'E4EEDC' '6B9B57' 5;Txt $s ($xs[$i]+10) 211 146 28 $labels[$i][0] 16 '213B2B' $true 2;Txt $s ($xs[$i]+12) 250 142 36 $labels[$i][1] 12 '526657' $false 2};Line $s 222 246 279 246;Line $s 450 246 520 246;Line $s 690 246 740 246
Txt $s 56 345 820 70 'QNX mechanisms: timer_create(CLOCK_MONOTONIC), name_attach/name_open, MsgSend/MsgReceive/MsgReply, pthread mutex with priority inheritance.' 17 '314637'
Txt $s 56 430 800 36 'All ranges are synthetic; no Raspberry Pi or UWB hardware is needed.' 14 '718074' $false
# 4 race
$s=Base $pres 'Concurrency fault 1: shared-data race' '04'
Txt $s 54 100 405 55 'Two writers can overwrite another update.' 21 '213B2B' $true
Box $s 55 190 360 172 'F7E8DE' 'D77955' 5;Txt $s 78 210 310 28 'BASELINE • NO MUTEX' 14 '8F4735' $true;Txt $s 78 252 300 56 '540,777 / 1,000,000' 26 '8F4735' $true;Txt $s 78 310 290 24 'lost updates observed' 15 '8F4735'
Box $s 480 190 360 172 'E4EEDC' '6B9B57' 5;Txt $s 505 210 310 28 'RESOLUTION • MUTEX' 14 '31583A' $true;Txt $s 505 252 300 56 '1,000,000 / 1,000,000' 24 '31583A' $true;Txt $s 505 310 290 24 'expected count restored' 15 '31583A'
Txt $s 55 405 780 42 'Transfer to the application: protect the complete range-frame update/read, or pass immutable frames through IPC.' 15 '405547'
# 5 IPC
$s=Base $pres 'Concurrency fault 2: synchronous IPC blocking' '05'
Txt $s 55 93 790 40 'A QNX MsgSend caller waits until the server replies.' 20 '213B2B' $true
Box $s 75 170 330 210 'F7E8DE' 'D77955' 5;Txt $s 100 190 285 25 'BASELINE • ANALYTICS FIRST' 14 '8F4735' $true;Txt $s 102 238 270 52 '151.336 ms' 30 '8F4735' $true;Txt $s 102 294 250 38 '5/5 misses at a 100 ms deadline' 14 '8F4735'
Box $s 510 170 330 210 'E4EEDC' '6B9B57' 5;Txt $s 535 190 285 25 'RESOLUTION • REPLY FIRST' 14 '31583A' $true;Txt $s 537 238 270 52 '0.409 ms max' 26 '31583A' $true;Txt $s 537 294 250 38 '0/5 misses; analytics deferred' 14 '31583A'
Line $s 435 270 495 270 '6B9B57' 3;Txt $s 70 420 780 50 'Move slow work after MsgReply; bound queues and define what happens to stale telemetry.' 16 '405547'
# 6 RTOS matrix
$s=Base $pres 'RTOS comparison for this application' '06'
$data=@(@('QNX Neutrino','FreeRTOS','VxWorks'),@('Protected processes; native MsgSend/Reply','Compact tasks; queues/semaphores','RTP isolation; queues; partition options'),@('Strong match for multi-process QNX coursework','Good fit for low-cost sensor firmware','Commercial option for supported platforms'))
for($col=0;$col -lt 3;$col++){$x=54+$col*292;$fills=@('E4EEDC','EAF1E5','E9EEE5');Box $s $x 128 260 260 $fills[$col] '6B9B57' 5;Txt $s ($x+18) 150 224 34 $data[0][$col] 20 '213B2B' $true;Txt $s ($x+18) 205 224 95 $data[1][$col] 14 '405547';Txt $s ($x+18) 316 224 58 $data[2][$col] 13 '526657'}
Txt $s 56 430 820 35 'Qualitative comparison from published studies and vendor docs; this project did not benchmark other kernels.' 13 '718074'
# 7 results
$s=Base $pres 'SIL results: simulated NLOS correction' '07'
Txt $s 56 98 780 40 '50 synthetic frames • one injected NLOS range every fifth frame' 18 '213B2B' $true
Box $s 70 177 320 190 'E4EEDC' '6B9B57' 5;Txt $s 95 195 270 24 'ALL FOUR RANGES' 14 '405547' $true;Txt $s 95 242 270 50 'RMSE 0.263879 m' 23 '213B2B' $true
Box $s 500 177 320 190 'DDEBD2' '6B9B57' 5;Txt $s 525 195 270 24 'FLAGGED RANGE DROPPED' 14 '31583A' $true;Txt $s 525 242 270 50 'RMSE 0.017903 m' 23 '213B2B' $true
Txt $s 95 310 710 32 '93.2% reduction in this deterministic SIL run' 17 '31583A' $true
Txt $s 56 410 830 60 'This is not the IUKF used in the paper and is not directly comparable to its greenhouse field result. Latest local broker processing max: 2.578 μs; excludes queueing and actuator IPC.' 13 '718074'
# 8 close
$s=Base $pres 'What we learned • what remains' '08'
Box $s 54 112 400 294 'E4EEDC' '6B9B57' 5;Txt $s 78 134 345 30 'DEMONSTRATED' 16 '31583A' $true;Txt $s 78 182 340 192 '• Process-separated QNX SIL\n• UWB range and NLOS simulation\n• Race repair with a mutex\n• IPC deadline repair by replying first\n• Evidence logged to CSV and text' 16 '405547'
Box $s 500 112 390 294 'F1E8DD' 'D7A47E' 5;Txt $s 524 134 340 30 'LIMITS / NEXT STEPS' 16 '8F573A' $true;Txt $s 524 182 330 195 '• Synthetic channel flag; no IUKF\n• Toy token/checksum; no real auth\n• VMware timing is not WCET proof\n• Repeat runs and inspect .kev traces\n• Add team names, contributions, reflection' 15 '675343'
Txt $s 55 438 820 34 'Q&A • [insert group members and each speaker contribution]' 16 '213B2B' $true
$pres.SaveAs($out);$pdf="D:\QNX\work\greenhouse_uwb_sil\deliverables\Greenhouse_UWB_QNX_SIL.pdf";$pres.SaveAs($pdf,32);$pres.Close();$app.Quit();[System.Runtime.InteropServices.Marshal]::ReleaseComObject($pres)|Out-Null;[System.Runtime.InteropServices.Marshal]::ReleaseComObject($app)|Out-Null;Write-Output $out;Write-Output $pdf





