package com.android.gazetsuv2.motion;

import android.animation.Animator;
import android.animation.AnimatorListenerAdapter;
import android.animation.AnimatorSet;
import android.animation.ObjectAnimator;
import android.animation.ValueAnimator;
import android.view.View;
import android.view.ViewGroup;
import android.view.animation.AccelerateDecelerateInterpolator;
import android.view.animation.AccelerateInterpolator;
import android.view.animation.AnticipateInterpolator;
import android.view.animation.AnticipateOvershootInterpolator;
import android.view.animation.BounceInterpolator;
import android.view.animation.DecelerateInterpolator;
import android.view.animation.LinearInterpolator;
import android.view.animation.OvershootInterpolator;
import android.animation.TimeInterpolator;

public class Animate {

    private View view;
    private AnimatorSet animatorSet;
    private long duration = 300;
    private long delay = 0;
    private TimeInterpolator interpolator = new AccelerateDecelerateInterpolator();
    private Runnable onStart;
    private Runnable onEnd;
    private boolean removeOnEnd = false;

    private Animate(View view) {
        this.view = view;
        this.animatorSet = new AnimatorSet();
    }

    public static Animate view(View view) {
        return new Animate(view);
    }

    // ========== COMBINATION SUPPORT ==========

    public Animate with(Animate other) {
        // Combine two animations to play together
        AnimatorSet combined = new AnimatorSet();
        combined.playTogether(this.animatorSet, other.animatorSet);
        this.animatorSet = combined;
        return this;
    }

    public Animate then(Animate other) {
        // Chain animations to play sequentially
        AnimatorSet combined = new AnimatorSet();
        combined.playSequentially(this.animatorSet, other.animatorSet);
        this.animatorSet = combined;
        return this;
    }

    // ========== FADE ANIMATIONS ==========

    public static Animate fadeIn(View view) {
        return view(view).fadeIn();
    }

    public Animate fadeIn() {
        view.setAlpha(0f);
        view.setVisibility(View.VISIBLE);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        animatorSet.play(alpha);
        return this;
    }

    public static Animate fadeOut(View view) {
        return view(view).fadeOut();
    }

    public Animate fadeOut() {
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 1f, 0f);
        animatorSet.play(alpha);
        return this;
    }

    public static Animate fadeInOut(View view, long visibleDuration) {
        return view(view).fadeInOut(visibleDuration);
    }

    public Animate fadeInOut(long visibleDuration) {
        ObjectAnimator fadeIn = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        fadeIn.setDuration(duration);

        ObjectAnimator fadeOut = ObjectAnimator.ofFloat(view, "alpha", 1f, 0f);
        fadeOut.setDuration(duration);
        fadeOut.setStartDelay(visibleDuration);

        animatorSet.playSequentially(fadeIn, fadeOut);
        return this;
    }

    // ========== SLIDE ANIMATIONS ==========

    public static Animate slideInLeft(View view) {
        return view(view).slideInLeft();
    }

    public Animate slideInLeft() {
        view.setTranslationX(-view.getWidth());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationX", -view.getWidth(), 0f);
        animatorSet.play(translate);
        return this;
    }

    public static Animate slideInRight(View view) {
        return view(view).slideInRight();
    }

    public Animate slideInRight() {
        view.setTranslationX(view.getWidth());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationX", view.getWidth(), 0f);
        animatorSet.play(translate);
        return this;
    }

    public static Animate slideInTop(View view) {
        return view(view).slideInTop();
    }

    public Animate slideInTop() {
        view.setTranslationY(-view.getHeight());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationY", -view.getHeight(), 0f);
        animatorSet.play(translate);
        return this;
    }

    public static Animate slideInBottom(View view) {
        return view(view).slideInBottom();
    }

    public Animate slideInBottom() {
        view.setTranslationY(view.getHeight());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationY", view.getHeight(), 0f);
        animatorSet.play(translate);
        return this;
    }

    public static Animate slideOutLeft(View view) {
        return view(view).slideOutLeft();
    }

    public Animate slideOutLeft() {
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationX", 0f, -view.getWidth());
        animatorSet.play(translate);
        return this;
    }

    public static Animate slideOutRight(View view) {
        return view(view).slideOutRight();
    }

    public Animate slideOutRight() {
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationX", 0f, view.getWidth());
        animatorSet.play(translate);
        return this;
    }

    public static Animate slideOutTop(View view) {
        return view(view).slideOutTop();
    }

    public Animate slideOutTop() {
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationY", 0f, -view.getHeight());
        animatorSet.play(translate);
        return this;
    }

    public static Animate slideOutBottom(View view) {
        return view(view).slideOutBottom();
    }

    public Animate slideOutBottom() {
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationY", 0f, view.getHeight());
        animatorSet.play(translate);
        return this;
    }

    // ========== SCALE ANIMATIONS ==========

    public static Animate scaleIn(View view) {
        return view(view).scaleIn();
    }

    public Animate scaleIn() {
        view.setScaleX(0f);
        view.setScaleY(0f);
        view.setVisibility(View.VISIBLE);
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX", 0f, 1f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY", 0f, 1f);
        animatorSet.playTogether(scaleX, scaleY);
        return this;
    }

    public static Animate scaleOut(View view) {
        return view(view).scaleOut();
    }

    public Animate scaleOut() {
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX", 1f, 0f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY", 1f, 0f);
        animatorSet.playTogether(scaleX, scaleY);
        return this;
    }

    public static Animate zoomIn(View view) {
        return view(view).zoomIn();
    }

    public Animate zoomIn() {
        view.setScaleX(0.3f);
        view.setScaleY(0.3f);
        view.setAlpha(0f);
        view.setVisibility(View.VISIBLE);
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX", 0.3f, 1f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY", 0.3f, 1f);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        animatorSet.playTogether(scaleX, scaleY, alpha);
        return this;
    }

    public static Animate zoomOut(View view) {
        return view(view).zoomOut();
    }

    public Animate zoomOut() {
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX", 1f, 0.3f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY", 1f, 0.3f);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 1f, 0f);
        animatorSet.playTogether(scaleX, scaleY, alpha);
        return this;
    }

    public static Animate pulse(View view) {
        return view(view).pulse();
    }

    public Animate pulse() {
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX", 1f, 1.1f, 1f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY", 1f, 1.1f, 1f);
        animatorSet.playTogether(scaleX, scaleY);
        return this;
    }

    // ========== ROTATION ANIMATIONS ==========

    public static Animate rotate(View view, float degrees) {
        return view(view).rotate(degrees);
    }

    public Animate rotate(float degrees) {
        ObjectAnimator rotation = ObjectAnimator.ofFloat(view, "rotation", 0f, degrees);
        animatorSet.play(rotation);
        return this;
    }

    public static Animate rotateIn(View view) {
        return view(view).rotateIn();
    }

    public Animate rotateIn() {
        view.setRotation(-180f);
        view.setAlpha(0f);
        view.setVisibility(View.VISIBLE);
        ObjectAnimator rotation = ObjectAnimator.ofFloat(view, "rotation", -180f, 0f);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        animatorSet.playTogether(rotation, alpha);
        return this;
    }

    public static Animate rotateOut(View view) {
        return view(view).rotateOut();
    }

    public Animate rotateOut() {
        ObjectAnimator rotation = ObjectAnimator.ofFloat(view, "rotation", 0f, 180f);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 1f, 0f);
        animatorSet.playTogether(rotation, alpha);
        return this;
    }

    public static Animate spin(View view) {
        return view(view).spin();
    }

    public Animate spin() {
        ObjectAnimator rotation = ObjectAnimator.ofFloat(view, "rotation", 0f, 360f);
        animatorSet.play(rotation);
        return this;
    }

    // ========== FLIP ANIMATIONS ==========

    public static Animate flipHorizontal(View view) {
        return view(view).flipHorizontal();
    }

    public Animate flipHorizontal() {
        ObjectAnimator flip = ObjectAnimator.ofFloat(view, "rotationY", 0f, 360f);
        animatorSet.play(flip);
        return this;
    }

    public static Animate flipVertical(View view) {
        return view(view).flipVertical();
    }

    public Animate flipVertical() {
        ObjectAnimator flip = ObjectAnimator.ofFloat(view, "rotationX", 0f, 360f);
        animatorSet.play(flip);
        return this;
    }

    // ========== BOUNCE & SHAKE ==========

    public static Animate bounce(View view) {
        return view(view).bounce();
    }

    public Animate bounce() {
        ObjectAnimator translateY = ObjectAnimator.ofFloat(view, "translationY", 0f, -50f, 0f);
        animatorSet.play(translateY);
        interpolator = new BounceInterpolator();
        return this;
    }

    public static Animate shake(View view) {
        return view(view).shake();
    }

    public Animate shake() {
        ObjectAnimator translateX = ObjectAnimator.ofFloat(view, "translationX",
                0f, 25f, -25f, 25f, -25f, 15f, -15f, 6f, -6f, 0f);
        animatorSet.play(translateX);
        return this;
    }

    public static Animate wobble(View view) {
        return view(view).wobble();
    }

    public Animate wobble() {
        ObjectAnimator rotation = ObjectAnimator.ofFloat(view, "rotation",
                0f, -5f, 5f, -5f, 5f, -3f, 3f, -1f, 1f, 0f);
        animatorSet.play(rotation);
        return this;
    }

    // ========== ATTENTION SEEKERS ==========

    public static Animate flash(View view) {
        return view(view).flash();
    }

    public Animate flash() {
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha",
                1f, 0f, 1f, 0f, 1f);
        animatorSet.play(alpha);
        duration = 500;
        return this;
    }

    public static Animate heartbeat(View view) {
        return view(view).heartbeat();
    }

    public Animate heartbeat() {
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX",
                1f, 1.3f, 1f, 1.3f, 1f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY",
                1f, 1.3f, 1f, 1.3f, 1f);
        animatorSet.playTogether(scaleX, scaleY);
        duration = 800;
        return this;
    }

    public static Animate rubberBand(View view) {
        return view(view).rubberBand();
    }

    public Animate rubberBand() {
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX",
                1f, 1.25f, 0.75f, 1.15f, 0.95f, 1.05f, 1f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY",
                1f, 0.75f, 1.25f, 0.85f, 1.05f, 0.95f, 1f);
        animatorSet.playTogether(scaleX, scaleY);
        duration = 800;
        return this;
    }

    public static Animate swing(View view) {
        return view(view).swing();
    }

    public Animate swing() {
        ObjectAnimator rotation = ObjectAnimator.ofFloat(view, "rotation",
                0f, 15f, -10f, 5f, -5f, 0f);
        animatorSet.play(rotation);
        duration = 800;
        return this;
    }

    public static Animate tada(View view) {
        return view(view).tada();
    }

    public Animate tada() {
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX",
                1f, 0.9f, 0.9f, 1.1f, 1.1f, 1.1f, 1.1f, 1.1f, 1.1f, 1f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY",
                1f, 0.9f, 0.9f, 1.1f, 1.1f, 1.1f, 1.1f, 1.1f, 1.1f, 1f);
        ObjectAnimator rotation = ObjectAnimator.ofFloat(view, "rotation",
                0f, -3f, -3f, 3f, -3f, 3f, -3f, 3f, -3f, 0f);
        animatorSet.playTogether(scaleX, scaleY, rotation);
        duration = 1000;
        return this;
    }

    // ========== CONFIGURATION ==========

    public Animate duration(long millis) {
        this.duration = millis;
        return this;
    }

    public Animate delay(long millis) {
        this.delay = millis;
        return this;
    }

    public Animate spring() {
        interpolator = new OvershootInterpolator();
        return this;
    }

    public Animate accelerate() {
        interpolator = new AccelerateInterpolator();
        return this;
    }

    public Animate decelerate() {
        interpolator = new DecelerateInterpolator();
        return this;
    }

    public Animate linear() {
        interpolator = new LinearInterpolator();
        return this;
    }

    public Animate anticipate() {
        interpolator = new AnticipateInterpolator();
        return this;
    }

    public Animate overshoot() {
        interpolator = new OvershootInterpolator();
        return this;
    }

    public Animate bounceInterpolator() {
        interpolator = new BounceInterpolator();
        return this;
    }

    public Animate anticipateOvershoot() {
        interpolator = new AnticipateOvershootInterpolator();
        return this;
    }

    public Animate interpolator(TimeInterpolator interpolator) {
        this.interpolator = interpolator;
        return this;
    }

    public Animate repeat(int count) {
        for (Animator animator : animatorSet.getChildAnimations()) {
            if (animator instanceof ValueAnimator) {
                ((ValueAnimator) animator).setRepeatCount(count);
            }
        }
        return this;
    }

    public Animate repeatInfinite() {
        return repeat(ValueAnimator.INFINITE);
    }

    public Animate onStart(Runnable callback) {
        this.onStart = callback;
        return this;
    }

    public Animate onEnd(Runnable callback) {
        this.onEnd = callback;
        return this;
    }

    public Animate removeOnEnd() {
        this.removeOnEnd = true;
        return this;
    }

    public Animate hideOnEnd() {
        return onEnd(() -> view.setVisibility(View.GONE));
    }

    // ========== EXECUTION ==========

    public void start() {
        animatorSet.setDuration(duration);
        animatorSet.setStartDelay(delay);
        animatorSet.setInterpolator(interpolator);

        animatorSet.addListener(new AnimatorListenerAdapter() {
            @Override
            public void onAnimationStart(Animator animation) {
                if (onStart != null) onStart.run();
            }

            @Override
            public void onAnimationEnd(Animator animation) {
                if (onEnd != null) onEnd.run();
                if (removeOnEnd && view.getParent() instanceof ViewGroup) {
                    ((ViewGroup) view.getParent()).removeView(view);
                }
            }
        });

        animatorSet.start();
    }

    public void cancel() {
        if (animatorSet != null && animatorSet.isRunning()) {
            animatorSet.cancel();
        }
    }

    // ========== CUSTOM COMBINATIONS ==========

    // Helper method to add animator to current set
    private void addAnimator(ObjectAnimator animator) {
        if (animatorSet.getChildAnimations().isEmpty()) {
            animatorSet.play(animator);
        } else {
            AnimatorSet newSet = new AnimatorSet();
            newSet.playTogether(animatorSet, animator);
            animatorSet = newSet;
        }
    }

    // Combine fade + slide
    public static Animate fadeSlideInLeft(View view) {
        Animate anim = view(view);
        view.setAlpha(0f);
        view.setTranslationX(-view.getWidth());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationX", -view.getWidth(), 0f);
        anim.animatorSet.playTogether(alpha, translate);
        return anim;
    }

    public static Animate fadeSlideInRight(View view) {
        Animate anim = view(view);
        view.setAlpha(0f);
        view.setTranslationX(view.getWidth());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationX", view.getWidth(), 0f);
        anim.animatorSet.playTogether(alpha, translate);
        return anim;
    }

    public static Animate fadeSlideInTop(View view) {
        Animate anim = view(view);
        view.setAlpha(0f);
        view.setTranslationY(-view.getHeight());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationY", -view.getHeight(), 0f);
        anim.animatorSet.playTogether(alpha, translate);
        return anim;
    }

    public static Animate fadeSlideInBottom(View view) {
        Animate anim = view(view);
        view.setAlpha(0f);
        view.setTranslationY(view.getHeight());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationY", view.getHeight(), 0f);
        anim.animatorSet.playTogether(alpha, translate);
        return anim;
    }

    // Combine scale + rotate
    public static Animate scaleRotateIn(View view) {
        Animate anim = view(view);
        view.setScaleX(0f);
        view.setScaleY(0f);
        view.setRotation(-180f);
        view.setVisibility(View.VISIBLE);
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX", 0f, 1f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY", 0f, 1f);
        ObjectAnimator rotation = ObjectAnimator.ofFloat(view, "rotation", -180f, 0f);
        anim.animatorSet.playTogether(scaleX, scaleY, rotation);
        return anim;
    }

    // Combine fade + scale + rotate
    public static Animate comboIn(View view) {
        Animate anim = view(view);
        view.setAlpha(0f);
        view.setScaleX(0.3f);
        view.setScaleY(0.3f);
        view.setRotation(180f);
        view.setVisibility(View.VISIBLE);
        ObjectAnimator alpha = ObjectAnimator.ofFloat(view, "alpha", 0f, 1f);
        ObjectAnimator scaleX = ObjectAnimator.ofFloat(view, "scaleX", 0.3f, 1f);
        ObjectAnimator scaleY = ObjectAnimator.ofFloat(view, "scaleY", 0.3f, 1f);
        ObjectAnimator rotation = ObjectAnimator.ofFloat(view, "rotation", 180f, 0f);
        anim.animatorSet.playTogether(alpha, scaleX, scaleY, rotation);
        return anim;
    }

    // Slide + bounce
    public static Animate slideBounceLef(View view) {
        Animate anim = view(view);
        view.setTranslationX(-view.getWidth());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationX", -view.getWidth(), 0f);
        anim.animatorSet.play(translate);
        anim.interpolator = new BounceInterpolator();
        return anim;
    }

    public static Animate slideBounceRight(View view) {
        Animate anim = view(view);
        view.setTranslationX(view.getWidth());
        view.setVisibility(View.VISIBLE);
        ObjectAnimator translate = ObjectAnimator.ofFloat(view, "translationX", view.getWidth(), 0f);
        anim.animatorSet.play(translate);
        anim.interpolator = new BounceInterpolator();
        return anim;
    }
}