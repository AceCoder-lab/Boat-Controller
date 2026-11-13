import 'dart:math' as math;
import 'package:flutter/material.dart';

void main() {
  runApp(const BoatControllerApp());
}

const Color navy = Color(0xFF000719);
const Color cardColor = Color(0xFF00152D);
const Color cyan = Color(0xFF00C8FF);
const Color green = Color(0xFF00E99A);
const Color red = Color(0xFFFF263D);
const Color white = Color(0xFFF5F8FF);

class BoatControllerApp extends StatelessWidget {
  const BoatControllerApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      debugShowCheckedModeBanner: false,
      theme: ThemeData.dark(),
      home: const BoatDashboard(),
    );
  }
}

class BoatDashboard extends StatefulWidget {
  const BoatDashboard({super.key});

  @override
  State<BoatDashboard> createState() => _BoatDashboardState();
}

class _BoatDashboardState extends State<BoatDashboard> {
  String _status = 'Connected';
  Color _statusColor = green;
  bool _automaticMode = false;
  bool _alarmArmed = false;
  String _direction = 'IDLE';

  TimeOfDay _alarmTime = const TimeOfDay(hour: 14, minute: 0);

  // Sunday = 0, Monday = 1 ... Saturday = 6
  Set<int> _repeatDays = {};

  final List<String> _dayLetters = [
    'S', 'M', 'T', 'W', 'T', 'F', 'S'
  ];

  final List<String> _dayNames = [
    'Sunday',
    'Monday',
    'Tuesday',
    'Wednesday',
    'Thursday',
    'Friday',
    'Saturday',
  ];

  void _start() {
    setState(() {
      _status = 'Running';
      _statusColor = green;
    });
  }

  void _stop() {
    setState(() {
      _status = 'Stopped';
      _statusColor = red;
      _direction = 'IDLE';
      _automaticMode = false;
    });
  }

  void _toggleAutomatic() {
    setState(() {
      _automaticMode = !_automaticMode;
      _direction = 'IDLE';
    });
  }

  void _toggleAlarm(bool value) {
    setState(() {
      _alarmArmed = value;
    });
  }

  void _setDirection(String direction) {
    if (_automaticMode) return;
    setState(() => _direction = direction);
  }

  String _getRepeatSummary() {
    if (_repeatDays.isEmpty) {
      return 'One-time activation';
    }

    if (_repeatDays.length == 7) {
      return 'Every day';
    }

    if (_repeatDays.length == 5 &&
        _repeatDays.containsAll({1, 2, 3, 4, 5})) {
      return 'Monday - Friday';
    }

    if (_repeatDays.length == 2 &&
        _repeatDays.containsAll({0, 6})) {
      return 'Weekends';
    }

    final selected = _repeatDays.toList()..sort();

    return selected
        .map((day) => _dayNames[day].substring(0, 3))
        .join(', ');
  }

  Future<void> _editAlarm() async {
    TimeOfDay selectedTime = _alarmTime;
    Set<int> selectedDays = Set<int>.from(_repeatDays);

    await showDialog(
      context: context,
      builder: (dialogContext) {
        return StatefulBuilder(
          builder: (context, dialogSetState) {
            return AlertDialog(
              backgroundColor: cardColor,
              shape: RoundedRectangleBorder(
                borderRadius: BorderRadius.circular(20),
                side: const BorderSide(color: cyan, width: 1.2),
              ),
              title: const Text(
                'EDIT RUN ALARM',
                style: TextStyle(
                  color: cyan,
                  fontSize: 17,
                  fontWeight: FontWeight.bold,
                  letterSpacing: 1,
                ),
              ),
              content: SingleChildScrollView(
                child: Column(
                  mainAxisSize: MainAxisSize.min,
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    const Text(
                      'ALARM TIME',
                      style: TextStyle(
                        color: white,
                        fontWeight: FontWeight.bold,
                        fontSize: 12,
                        letterSpacing: 1,
                      ),
                    ),
                    const SizedBox(height: 12),
                    Center(
                      child: InkWell(
                        borderRadius: BorderRadius.circular(14),
                        onTap: () async {
                          final picked = await showTimePicker(
                            context: dialogContext,
                            initialTime: selectedTime,
                          );

                          if (picked != null) {
                            dialogSetState(() {
                              selectedTime = picked;
                            });
                          }
                        },
                        child: Container(
                          padding: const EdgeInsets.symmetric(
                            horizontal: 24,
                            vertical: 15,
                          ),
                          decoration: BoxDecoration(
                            color: navy,
                            borderRadius: BorderRadius.circular(14),
                            border: Border.all(color: cyan),
                          ),
                          child: Row(
                            mainAxisSize: MainAxisSize.min,
                            children: [
                              const Icon(
                                Icons.access_time,
                                color: cyan,
                                size: 23,
                              ),
                              const SizedBox(width: 12),
                              Text(
                                selectedTime.format(context),
                                style: const TextStyle(
                                  color: white,
                                  fontSize: 27,
                                  fontWeight: FontWeight.bold,
                                ),
                              ),
                            ],
                          ),
                        ),
                      ),
                    ),
                    const SizedBox(height: 25),
                    const Text(
                      'REPEAT DAYS',
                      style: TextStyle(
                        color: white,
                        fontWeight: FontWeight.bold,
                        fontSize: 12,
                        letterSpacing: 1,
                      ),
                    ),
                    const SizedBox(height: 5),
                    const Text(
                      'Select the days when the alarm should repeat.',
                      style: TextStyle(
                        color: Colors.white60,
                        fontSize: 11,
                      ),
                    ),
                    const SizedBox(height: 14),
                    Row(
                      mainAxisAlignment: MainAxisAlignment.spaceBetween,
                      children: List.generate(7, (index) {
                        final isSelected =
                            selectedDays.contains(index);

                        return Tooltip(
                          message: _dayNames[index],
                          child: GestureDetector(
                            onTap: () {
                              dialogSetState(() {
                                if (isSelected) {
                                  selectedDays.remove(index);
                                } else {
                                  selectedDays.add(index);
                                }
                              });
                            },
                            child: AnimatedContainer(
                              duration:
                                  const Duration(milliseconds: 150),
                              width: 36,
                              height: 42,
                              alignment: Alignment.center,
                              decoration: BoxDecoration(
                                color: isSelected
                                    ? cyan.withOpacity(0.2)
                                    : navy,
                                borderRadius:
                                    BorderRadius.circular(10),
                                border: Border.all(
                                  color: isSelected
                                      ? cyan
                                      : Colors.white24,
                                  width: isSelected ? 1.5 : 1,
                                ),
                              ),
                              child: Text(
                                _dayLetters[index],
                                style: TextStyle(
                                  color:
                                      isSelected ? cyan : white,
                                  fontWeight: FontWeight.bold,
                                  fontSize: 15,
                                ),
                              ),
                            ),
                          ),
                        );
                      }),
                    ),
                    const SizedBox(height: 18),
                    Wrap(
                      spacing: 8,
                      runSpacing: 8,
                      children: [
                        _quickDayButton(
                          label: 'Every day',
                          selected: selectedDays.length == 7,
                          onTap: () {
                            dialogSetState(() {
                              selectedDays = {
                                0, 1, 2, 3, 4, 5, 6
                              };
                            });
                          },
                        ),
                        _quickDayButton(
                          label: 'Weekdays',
                          selected: selectedDays.length == 5 &&
                              selectedDays.containsAll(
                                {1, 2, 3, 4, 5},
                              ),
                          onTap: () {
                            dialogSetState(() {
                              selectedDays = {1, 2, 3, 4, 5};
                            });
                          },
                        ),
                        _quickDayButton(
                          label: 'Weekends',
                          selected: selectedDays.length == 2 &&
                              selectedDays.containsAll({0, 6}),
                          onTap: () {
                            dialogSetState(() {
                              selectedDays = {0, 6};
                            });
                          },
                        ),
                        _quickDayButton(
                          label: 'Clear',
                          selected: selectedDays.isEmpty,
                          onTap: () {
                            dialogSetState(() {
                              selectedDays.clear();
                            });
                          },
                        ),
                      ],
                    ),
                  ],
                ),
              ),
              actions: [
                TextButton(
                  onPressed: () =>
                      Navigator.pop(dialogContext),
                  child: const Text(
                    'CANCEL',
                    style: TextStyle(color: Colors.white60),
                  ),
                ),
                ElevatedButton(
                  style: ElevatedButton.styleFrom(
                    backgroundColor: cyan,
                    foregroundColor: navy,
                  ),
                  onPressed: () {
                    setState(() {
                      _alarmTime = selectedTime;
                      _repeatDays =
                          Set<int>.from(selectedDays);
                    });
                    Navigator.pop(dialogContext);
                  },
                  child: const Text(
                    'SAVE',
                    style: TextStyle(
                      fontWeight: FontWeight.bold,
                    ),
                  ),
                ),
              ],
            );
          },
        );
      },
    );
  }

  Widget _quickDayButton({
    required String label,
    required bool selected,
    required VoidCallback onTap,
  }) {
    return OutlinedButton(
      onPressed: onTap,
      style: OutlinedButton.styleFrom(
        foregroundColor: selected ? cyan : white,
        side: BorderSide(
          color: selected ? cyan : Colors.white24,
        ),
        padding: const EdgeInsets.symmetric(
          horizontal: 10,
          vertical: 7,
        ),
        visualDensity: VisualDensity.compact,
      ),
      child: Text(
        label,
        style: const TextStyle(fontSize: 11),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: navy,
      body: SafeArea(
        child: LayoutBuilder(
          builder: (context, constraints) {
            final width = constraints.maxWidth;
            final height = constraints.maxHeight;
            final scale = math.min(width / 390, height / 820)
                .clamp(0.65, 1.0).toDouble();

            return Padding(
              padding: EdgeInsets.fromLTRB(
                20 * scale, 12 * scale, 20 * scale, 0,
              ),
              child: Column(
                children: [
                  Text(
                    'BOAT DASHBOARD',
                    textAlign: TextAlign.center,
                    style: TextStyle(
                      color: white,
                      fontSize: 25 * scale,
                      fontWeight: FontWeight.bold,
                      letterSpacing: 2,
                    ),
                  ),
                  SizedBox(height: 5 * scale),
                  Text(
                    'R E M O T E   C O N T R O L L E R',
                    style: TextStyle(
                      color: cyan,
                      fontSize: 11 * scale,
                      fontWeight: FontWeight.w600,
                    ),
                  ),
                  SizedBox(height: 9 * scale),

                  // DEVICE CONNECTION INDICATOR
                  Container(
                    padding: EdgeInsets.symmetric(
                      horizontal: 12 * scale,
                      vertical: 5 * scale,
                    ),
                    decoration: BoxDecoration(
                      color: cardColor,
                      borderRadius:
                          BorderRadius.circular(20 * scale),
                      border: Border.all(
                        color: cyan.withOpacity(0.65),
                      ),
                    ),
                    child: Row(
                      mainAxisSize: MainAxisSize.min,
                      children: [
                        Icon(
                          Icons.wifi,
                          color: green,
                          size: 15 * scale,
                        ),
                        SizedBox(width: 7 * scale),
                        Text(
                          'DEVICE CONNECTED',
                          style: TextStyle(
                            color: green,
                            fontSize: 10 * scale,
                            fontWeight: FontWeight.bold,
                            letterSpacing: 1,
                          ),
                        ),
                        SizedBox(width: 6 * scale),
                        Container(
                          width: 6 * scale,
                          height: 6 * scale,
                          decoration: BoxDecoration(
                            color: green,
                            shape: BoxShape.circle,
                            boxShadow: [
                              BoxShadow(
                                color: green.withOpacity(0.7),
                                blurRadius: 5 * scale,
                              ),
                            ],
                          ),
                        ),
                      ],
                    ),
                  ),

                  SizedBox(height: 20 * scale),

                  // STATUS CARD
                  Container(
                    height: 96 * scale,
                    decoration: BoxDecoration(
                      color: cardColor,
                      borderRadius:
                          BorderRadius.circular(19 * scale),
                      border: Border.all(
                        color: cyan,
                        width: 1.2,
                      ),
                    ),
                    child: Row(
                      children: [
                        Expanded(
                          child: StatusItem(
                            icon: Icons.wifi,
                            label: 'STATUS',
                            value: _status,
                            color: _statusColor,
                            scale: scale,
                          ),
                        ),
                        Container(width: 1.2, color: cyan),
                        Expanded(
                          child: StatusItem(
                            icon: Icons.battery_full,
                            label: 'BATTERY',
                            value: '78%',
                            color: green,
                            scale: scale,
                          ),
                        ),
                        Container(width: 1.2, color: cyan),
                        Expanded(
                          child: StatusItem(
                            icon: Icons.tune,
                            label: 'MODE',
                            value: _automaticMode
                                ? 'Automatic'
                                : 'Manual',
                            color: cyan,
                            scale: scale,
                          ),
                        ),
                      ],
                    ),
                  ),

                  SizedBox(height: 16 * scale),

                  // AUTOMATIC RUN ALARM
                  GestureDetector(
                    onTap: _editAlarm,
                    child: Container(
                      height: 108 * scale,
                      padding: EdgeInsets.symmetric(
                        horizontal: 19 * scale,
                      ),
                      decoration: BoxDecoration(
                        color: cardColor,
                        borderRadius:
                            BorderRadius.circular(19 * scale),
                        border: Border.all(
                          color: cyan,
                          width: 1.2,
                        ),
                      ),
                      child: Row(
                        children: [
                          Icon(
                            Icons.alarm,
                            color: cyan,
                            size: 39 * scale,
                          ),
                          SizedBox(width: 16 * scale),
                          Expanded(
                            child: Column(
                              mainAxisAlignment:
                                  MainAxisAlignment.center,
                              crossAxisAlignment:
                                  CrossAxisAlignment.start,
                              children: [
                                Text(
                                  'AUTOMATIC RUN ALARM',
                                  style: TextStyle(
                                    color: cyan,
                                    fontSize: 12 * scale,
                                    fontWeight: FontWeight.bold,
                                  ),
                                ),
                                SizedBox(height: 5 * scale),
                                Text(
                                  _alarmTime.format(context),
                                  style: TextStyle(
                                    color: white,
                                    fontSize: 24 * scale,
                                    fontWeight: FontWeight.bold,
                                  ),
                                ),
                                Text(
                                  _getRepeatSummary(),
                                  maxLines: 1,
                                  overflow: TextOverflow.ellipsis,
                                  style: TextStyle(
                                    color: Colors.white70,
                                    fontSize: 11 * scale,
                                  ),
                                ),
                              ],
                            ),
                          ),

                          // ALARM ON/OFF CONTROL
                          GestureDetector(
                            onTap: () {},
                            child: Column(
                              mainAxisAlignment:
                                  MainAxisAlignment.center,
                              children: [
                                Text(
                                  _alarmArmed
                                      ? 'ALARM ON'
                                      : 'ALARM OFF',
                                  style: TextStyle(
                                    color: _alarmArmed
                                        ? green
                                        : red,
                                    fontSize: 10 * scale,
                                    fontWeight: FontWeight.bold,
                                    letterSpacing: 0.5,
                                  ),
                                ),
                                SizedBox(height: 3 * scale),
                                Transform.scale(
                                  scale: 0.85 * scale,
                                  child: Switch(
                                    value: _alarmArmed,
                                    onChanged: _toggleAlarm,
                                    activeColor: green,
                                    activeTrackColor:
                                        green.withOpacity(0.3),
                                    inactiveThumbColor: red,
                                    inactiveTrackColor:
                                        red.withOpacity(0.25),
                                    trackOutlineColor:
                                        WidgetStateProperty.all(
                                      _alarmArmed ? green : red,
                                    ),
                                  ),
                                ),
                              ],
                            ),
                          ),
                        ],
                      ),
                    ),
                  ),

                  // INTERACTIVE D-PAD
                  Expanded(
                    child: LayoutBuilder(
                      builder: (context, controllerConstraints) {
                        final controllerSize = math.min(
                          width * 0.76,
                          controllerConstraints.maxHeight * 0.96,
                        );

                        return Center(
                          child: Column(
                            mainAxisSize: MainAxisSize.min,
                            children: [
                              DPadController(
                                size: controllerSize,
                                direction: _direction,
                                disabled: _automaticMode,
                                onDirectionChanged:
                                    _setDirection,
                              ),
                              if (_automaticMode) ...[
                                SizedBox(height: 9 * scale),
                                Text(
                                  'JOYSTICK LOCKED — AUTOMATIC MODE',
                                  textAlign: TextAlign.center,
                                  style: TextStyle(
                                    color: Colors.orangeAccent,
                                    fontSize: 10 * scale,
                                    fontWeight: FontWeight.bold,
                                    letterSpacing: 1,
                                  ),
                                ),
                              ],
                            ],
                          ),
                        );
                      },
                    ),
                  ),

                  // BOTTOM ACTION PANEL
                  ActionPanel(
                    scale: scale,
                    onStart: _start,
                    onStop: _stop,
                    onAutomatic: _toggleAutomatic,
                  ),
                ],
              ),
            );
          },
        ),
      ),
    );
  }
}

class StatusItem extends StatelessWidget {
  final IconData icon;
  final String label;
  final String value;
  final Color color;
  final double scale;

  const StatusItem({
    super.key,
    required this.icon,
    required this.label,
    required this.value,
    required this.color,
    required this.scale,
  });

  @override
  Widget build(BuildContext context) {
    return Column(
      mainAxisAlignment: MainAxisAlignment.center,
      children: [
        Icon(icon, color: color, size: 25 * scale),
        SizedBox(height: 5 * scale),
        Text(
          label,
          style: TextStyle(
            color: white,
            fontSize: 10 * scale,
          ),
        ),
        SizedBox(height: 4 * scale),
        FittedBox(
          fit: BoxFit.scaleDown,
          child: Text(
            value,
            style: TextStyle(
              color: color,
              fontSize: 14 * scale,
              fontWeight: FontWeight.bold,
            ),
          ),
        ),
      ],
    );
  }
}

// PRESS-AND-HOLD D-PAD
class DPadController extends StatelessWidget {
  final double size;
  final String direction;
  final bool disabled;
  final ValueChanged<String> onDirectionChanged;

  const DPadController({
    super.key,
    required this.size,
    required this.direction,
    required this.disabled,
    required this.onDirectionChanged,
  });

  @override
  Widget build(BuildContext context) {
    final s = size;

    Widget control({
      required String name,
      required IconData icon,
      required double left,
      required double top,
      required double width,
      required double height,
    }) {
      final active = direction == name;

      return Positioned(
        left: s * left,
        top: s * top,
        width: s * width,
        height: s * height,
        child: GestureDetector(
          behavior: HitTestBehavior.opaque,
          onTapDown: disabled
              ? null
              : (_) => onDirectionChanged(name),
          onTapUp: disabled
              ? null
              : (_) => onDirectionChanged('IDLE'),
          onTapCancel: disabled
              ? null
              : () => onDirectionChanged('IDLE'),
          child: AnimatedContainer(
            duration: const Duration(milliseconds: 100),
            decoration: BoxDecoration(
              color: active
                  ? cyan.withOpacity(0.3)
                  : Colors.transparent,
              borderRadius: BorderRadius.circular(12),
              border: active
                  ? Border.all(color: cyan, width: 1.5)
                  : null,
              boxShadow: active
                  ? [
                      BoxShadow(
                        color: cyan.withOpacity(0.5),
                        blurRadius: 14,
                      ),
                    ]
                  : [],
            ),
            child: Icon(
              icon,
              color: disabled
                  ? Colors.white24
                  : active
                      ? white
                      : cyan,
              size: s * 0.19,
            ),
          ),
        ),
      );
    }

    return SizedBox(
      width: s,
      height: s,
      child: Stack(
        children: [
          CustomPaint(
            size: Size(s, s),
            painter: DPadPainter(),
          ),
          control(
            name: 'FORWARD',
            icon: Icons.arrow_drop_up,
            left: 0.37,
            top: 0.02,
            width: 0.26,
            height: 0.29,
          ),
          control(
            name: 'REVERSE',
            icon: Icons.arrow_drop_down,
            left: 0.37,
            top: 0.69,
            width: 0.26,
            height: 0.29,
          ),
          control(
            name: 'LEFT',
            icon: Icons.arrow_left,
            left: 0.02,
            top: 0.37,
            width: 0.29,
            height: 0.26,
          ),
          control(
            name: 'RIGHT',
            icon: Icons.arrow_right,
            left: 0.69,
            top: 0.37,
            width: 0.29,
            height: 0.26,
          ),
          Center(
            child: Container(
              width: s * 0.22,
              height: s * 0.22,
              decoration: BoxDecoration(
                shape: BoxShape.circle,
                color: navy,
                border: Border.all(
                  color: cyan,
                  width: 1.5,
                ),
                boxShadow: [
                  BoxShadow(
                    color: cyan.withOpacity(0.18),
                    blurRadius: 9,
                  ),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }
}

// ORIGINAL D-PAD SHAPE
class DPadPainter extends CustomPainter {
  @override
  void paint(Canvas canvas, Size size) {
    final s = size.width;

    final path = Path()
      ..moveTo(s * 0.36, s * 0.02)
      ..lineTo(s * 0.64, s * 0.02)
      ..lineTo(s * 0.64, s * 0.30)
      ..lineTo(s * 0.70, s * 0.36)
      ..lineTo(s * 0.98, s * 0.36)
      ..lineTo(s * 0.98, s * 0.64)
      ..lineTo(s * 0.70, s * 0.64)
      ..lineTo(s * 0.64, s * 0.70)
      ..lineTo(s * 0.64, s * 0.98)
      ..lineTo(s * 0.36, s * 0.98)
      ..lineTo(s * 0.36, s * 0.70)
      ..lineTo(s * 0.30, s * 0.64)
      ..lineTo(s * 0.02, s * 0.64)
      ..lineTo(s * 0.02, s * 0.36)
      ..lineTo(s * 0.30, s * 0.36)
      ..lineTo(s * 0.36, s * 0.30)
      ..close();

    final fillPaint = Paint()
      ..color = cardColor
      ..style = PaintingStyle.fill;

    final glowPaint = Paint()
      ..color = cyan.withOpacity(0.65)
      ..style = PaintingStyle.stroke
      ..strokeWidth = 5
      ..maskFilter = const MaskFilter.blur(
        BlurStyle.normal,
        12,
      );

    final borderPaint = Paint()
      ..color = cyan
      ..style = PaintingStyle.stroke
      ..strokeWidth = 3;

    final innerPaint = Paint()
      ..color = const Color(0xFF0076B8)
      ..style = PaintingStyle.stroke
      ..strokeWidth = 1.3;

    canvas.drawPath(path, glowPaint);
    canvas.drawPath(path, fillPaint);
    canvas.drawPath(path, borderPaint);

    final innerPath = Path()
      ..moveTo(s * 0.39, s * 0.06)
      ..lineTo(s * 0.61, s * 0.06)
      ..lineTo(s * 0.61, s * 0.31)
      ..lineTo(s * 0.69, s * 0.39)
      ..lineTo(s * 0.94, s * 0.39)
      ..lineTo(s * 0.94, s * 0.61)
      ..lineTo(s * 0.69, s * 0.61)
      ..lineTo(s * 0.61, s * 0.69)
      ..lineTo(s * 0.61, s * 0.94)
      ..lineTo(s * 0.39, s * 0.94)
      ..lineTo(s * 0.39, s * 0.69)
      ..lineTo(s * 0.31, s * 0.61)
      ..lineTo(s * 0.06, s * 0.61)
      ..lineTo(s * 0.06, s * 0.39)
      ..lineTo(s * 0.31, s * 0.39)
      ..lineTo(s * 0.39, s * 0.31)
      ..close();

    canvas.drawPath(innerPath, innerPaint);
  }

  @override
  bool shouldRepaint(covariant CustomPainter oldDelegate) => false;
}

// BOTTOM ACTION PANEL
class ActionPanel extends StatelessWidget {
  final double scale;
  final VoidCallback onStart;
  final VoidCallback onStop;
  final VoidCallback onAutomatic;

  const ActionPanel({
    super.key,
    required this.scale,
    required this.onStart,
    required this.onStop,
    required this.onAutomatic,
  });

  @override
  Widget build(BuildContext context) {
    return CustomPaint(
      foregroundPainter: ActionPanelPainter(),
      child: ClipPath(
        clipper: ActionPanelClipper(),
        child: Container(
          width: double.infinity,
          color: navy,
          padding: EdgeInsets.fromLTRB(
            10 * scale, 19 * scale, 10 * scale, 10 * scale,
          ),
          child: Row(
            children: [
              Expanded(
                child: ActionButton(
                  icon: Icons.play_arrow,
                  title: 'START',
                  color: green,
                  scale: scale,
                  onTap: onStart,
                ),
              ),
              SizedBox(width: 10 * scale),
              Expanded(
                child: ActionButton(
                  icon: Icons.stop,
                  title: 'STOP',
                  color: red,
                  scale: scale,
                  onTap: onStop,
                ),
              ),
              SizedBox(width: 10 * scale),
              Expanded(
                child: ActionButton(
                  icon: Icons.autorenew,
                  title: 'AUTOMATIC',
                  color: cyan,
                  scale: scale,
                  onTap: onAutomatic,
                ),
              ),
            ],
          ),
        ),
      ),
    );
  }
}

class ActionPanelClipper extends CustomClipper<Path> {
  @override
  Path getClip(Size size) {
    return Path()
      ..moveTo(0, 28)
      ..lineTo(28, 0)
      ..lineTo(size.width - 28, 0)
      ..lineTo(size.width, 28)
      ..lineTo(size.width, size.height)
      ..lineTo(0, size.height)
      ..close();
  }

  @override
  bool shouldReclip(
    covariant CustomClipper<Path> oldClipper,
  ) => false;
}

class ActionPanelPainter extends CustomPainter {
  @override
  void paint(Canvas canvas, Size size) {
    final path = Path()
      ..moveTo(0, 28)
      ..lineTo(28, 0)
      ..lineTo(size.width - 28, 0)
      ..lineTo(size.width, 28);

    final paint = Paint()
      ..color = cyan
      ..style = PaintingStyle.stroke
      ..strokeWidth = 1.5;

    canvas.drawPath(path, paint);
  }

  @override
  bool shouldRepaint(covariant CustomPainter oldDelegate) => false;
}

class ActionButton extends StatelessWidget {
  final IconData icon;
  final String title;
  final Color color;
  final double scale;
  final VoidCallback onTap;

  const ActionButton({
    super.key,
    required this.icon,
    required this.title,
    required this.color,
    required this.scale,
    required this.onTap,
  });

  @override
  Widget build(BuildContext context) {
    return Material(
      color: Colors.transparent,
      child: InkWell(
        onTap: onTap,
        borderRadius: BorderRadius.circular(15 * scale),
        child: Ink(
          height: 76 * scale,
          decoration: BoxDecoration(
            color: color.withOpacity(0.13),
            borderRadius: BorderRadius.circular(15 * scale),
            border: Border.all(color: color, width: 2),
            boxShadow: [
              BoxShadow(
                color: color.withOpacity(0.12),
                blurRadius: 10,
              ),
            ],
          ),
          child: Column(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              Icon(icon, color: color, size: 25 * scale),
              SizedBox(height: 5 * scale),
              FittedBox(
                fit: BoxFit.scaleDown,
                child: Text(
                  title,
                  style: TextStyle(
                    color: color,
                    fontSize: 13 * scale,
                    fontWeight: FontWeight.bold,
                  ),
                ),
              ),
            ],
          ),
        ),
      ),
    );
  }
}
